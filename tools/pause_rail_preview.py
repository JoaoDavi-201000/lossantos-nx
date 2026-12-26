"""Inspect or stage a local GTA TU27 pause-rail XML; never overwrite input."""
import argparse
import re
from pathlib import Path
from xml.parsers import expat

HEADER = b"MENU_UNIQUE_ID_HEADER"
OLD = {
    b"MENU_UNIQUE_ID_MISSION_CREATOR",
    b"MENU_UNIQUE_ID_FRIENDS",
    b"MENU_UNIQUE_ID_GALLERY",
    b"MENU_UNIQUE_ID_STORE",
}


def without_legacy_tabs(data):
    closing_item = re.compile(rb"</Item\s*>")
    layout = expat.ParserCreate()
    layout.StartDoctypeDeclHandler = lambda *args: (_ for _ in ()).throw(
        ValueError("DTD is not supported in the pause XML")
    )
    stack, panels = [], []
    pending = None

    def start(tag, _attributes):
        stack.append((tag, layout.CurrentByteIndex, []))

    def content(value):
        if stack:
            stack[-1][2].append(value)

    def end(tag):
        nonlocal pending
        _, offset, text = stack.pop()
        if tag == "MenuScreen":
            pending = ("".join(text).strip().encode(), len(stack))
        elif tag == "MenuUniqueId" and pending and len(stack) == pending[1] + 2:
            if [item[0] for item in stack[-2:]] == ["MenuItems", "Item"]:
                ident = "".join(text).strip().encode()
                if pending[0] == HEADER and ident in OLD:
                    panels.append((ident, stack[-1][1], None))
        elif tag == "Item" and panels and panels[-1][1] == offset:
            match = closing_item.match(data, layout.CurrentByteIndex)
            if not match:
                raise ValueError("Expected an explicit Item closing tag")
            ident, first, _ = panels[-1]
            panels[-1] = (ident, first, match.end())
        elif tag == "MenuItems" and pending and len(stack) == pending[1]:
            pending = None

    layout.StartElementHandler, layout.EndElementHandler = start, end
    layout.CharacterDataHandler = content
    layout.Parse(data, True)
    if len(panels) != len(OLD) or {row[0] for row in panels} != OLD:
        raise ValueError("The expected four legacy tabs were not found exactly once")
    for _, first, last in sorted(panels, key=lambda row: row[1], reverse=True):
        if last is None:
            raise ValueError("Incomplete legacy Item")
        data = data[:first] + data[last:]
    expat.ParserCreate().Parse(data, True)
    return data


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("original", type=Path)
    p.add_argument("output", type=Path)
    args = p.parse_args()
    if args.original.resolve() == args.output.resolve():
        p.error("Output must be separate from the original")
    with args.original.open("rb") as source:
        data = source.read(4 * 1024 * 1024 + 1)
    if len(data) > 4 * 1024 * 1024:
        p.error("Pause XML is unexpectedly large")
    changed = without_legacy_tabs(data)
    with args.output.open("xb") as dest:
        dest.write(changed)


if __name__ == "__main__":
    main()
