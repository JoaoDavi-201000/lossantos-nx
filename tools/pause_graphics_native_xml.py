"""Stage the TU27 native Graphics screen in a private XML copy."""
import argparse
import re
from pathlib import Path
from xml.etree import ElementTree as ET
from pause_rail_preview import without_legacy_tabs

PANEL = "MENU_UNIQUE_ID_MISSION_CREATOR"
MODS = "MENU_UNIQUE_ID_FRIENDS"
STORY = "MENU_UNIQUE_ID_STORE"
CHEATS = "MENU_UNIQUE_ID_GALLERY"


def unique_panel(data, id_):
    # Known TU27 shape: a top-level Item begins with its MenuScreen field.
    pattern = rb"(?m)^\t\t<Item>\s*<MenuScreen>" + id_.encode() + rb"</MenuScreen>.*?^\t\t</Item>"
    hits = list(re.finditer(pattern, data, flags=re.S))
    if len(hits) != 1:
        raise ValueError(f"expected one TU27 screen: {id_}")
    return hits[0]


def apply(data):
    original = ET.fromstring(data)
    data = without_legacy_tabs(data)
    # Keep the original rail and its own scrolling. Only the four page bodies
    # are drawn by our renderer. One private trigger anchors native focus.
    for screen, tag, runtime in [(PANEL, "JJGFX", "SCRIPT"), (CHEATS, "JJCH", "GALLERY"), (STORY, "JJAC", "STORETAB"), (MODS, "JJMD", "FRIENDS")]:
        block = unique_panel(data, screen)
        if f"<type>{runtime}</type>".encode() not in block[0]:
            raise ValueError("unexpected TU27 page")
        body = f"""		<Item>
            <MenuScreen>{screen}</MenuScreen>
            <cGfxFilename>PAUSE_MENU_PAGES_SETTINGS</cGfxFilename>
            <runtime><type>SETTINGS</type></runtime>
            <depth>1</depth>
            <Flags>NeverGenerateMenuData AlwaysUseButtons</Flags>
            <MenuItems><Item><cTextId>{tag}_BODY</cTextId>
            <MenuAction>MENU_OPTION_ACTION_TRIGGER</MenuAction>
            <MenuUniqueIdHash>{tag}_FOCUS</MenuUniqueIdHash></Item></MenuItems>
            <ButtonList><ButtonPrompts/></ButtonList>
        </Item>""".replace("            ", "\t\t\t").replace("        </Item>", "\t\t</Item>").encode()
        data = data[:block.start()] + body + data[block.end():]
    for header in ("MENU_UNIQUE_ID_HEADER", "MENU_UNIQUE_ID_HEADER_MULTIPLAYER"):
        block = unique_panel(data, header)
        if header.endswith("MULTIPLAYER"):
            # This stub is not an online feature.
            cleaned, n = re.subn(
                rb"<Item>\s*<cTextId>PM_SCR_MIS</cTextId>\s*"
                rb"<MenuAction>MENU_OPTION_ACTION_LINK</MenuAction>\s*<MenuUniqueId>"
                + PANEL.encode() + rb"</MenuUniqueId>\s*</Item>", b"", block[0])
            if n != 1:
                raise ValueError("unexpected multiplayer rail")
        else:
            item = (f'<Item><cTextId>JJGFX_TAB</cTextId>'
                    f'<MenuAction>MENU_OPTION_ACTION_LINK</MenuAction>'
                    f'<MenuUniqueId>{PANEL}</MenuUniqueId></Item>').encode()
            cleaned = block[0].replace(b"</MenuItems>", item + b"<Item><cTextId>JJCH_TAB</cTextId><MenuAction>MENU_OPTION_ACTION_LINK</MenuAction><MenuUniqueId>MENU_UNIQUE_ID_GALLERY</MenuUniqueId></Item><Item><cTextId>JJAC_TAB</cTextId><MenuAction>MENU_OPTION_ACTION_LINK</MenuAction><MenuUniqueId>MENU_UNIQUE_ID_STORE</MenuUniqueId></Item><Item><cTextId>JJMD_TAB</cTextId><MenuAction>MENU_OPTION_ACTION_LINK</MenuAction><MenuUniqueId>MENU_UNIQUE_ID_FRIENDS</MenuUniqueId></Item>" + b"\n\t\t\t</MenuItems>", 1)
            if cleaned == block[0]:
                raise ValueError("missing top-level list")
        data = data[:block.start()] + cleaned + data[block.end():]
    controls = "MENU_UNIQUE_ID_SETTINGS_CONTROLS"
    block = unique_panel(data,controls)
    row = (b"<Item><cTextId>JJBTN_LAYOUT</cTextId>"
           b"<MenuAction>MENU_OPTION_ACTION_TRIGGER</MenuAction>"
           b"<MenuUniqueIdHash>JJBTN_SWAP</MenuUniqueIdHash></Item>")
    if b"JJBTN_" in data or block[0].count(b"<MenuItems>")!=1:
        raise ValueError("unexpected control panel")
    body = block[0].replace(b"<MenuItems>",b"<MenuItems>"+row,1)
    data = data[:block.start()]+body+data[block.end():]
    final = ET.fromstring(data)
    def get(root, key):
        return [e for e in root.iter("Item") if e.findtext("MenuScreen") == key]
    assert len(get(final, PANEL)) == 1
    assert len(get(final, "MENU_UNIQUE_ID_HEADER")) == 1
    assert len(get(final, controls)) == 1
    proof = ET.fromstring(ET.tostring(get(final,controls)[0]))
    items = proof.find("MenuItems")
    if items[0].findtext("cTextId")!="JJBTN_LAYOUT" or items[1].findtext("MenuPref")!="PREF_CONTROL_CONFIG":
        raise ValueError("wrong TU27 control order")
    items.text=items[0].tail
    items.remove(items[0])
    if ET.tostring(get(original,controls)[0]).strip()!=ET.tostring(proof).strip():
        raise ValueError("stock controls changed")
    for screen in (PANEL, CHEATS, STORY, MODS):
        assert len(get(final, screen))==1
        assert len(get(final, screen)[0].findall("MenuItems/Item"))==1
    assert [e.text for e in get(final,"MENU_UNIQUE_ID_HEADER")[0].findall("MenuItems/Item/MenuUniqueId")][-4:]==[PANEL,CHEATS,STORY,MODS]
    return data


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("source", type=Path)
    cli.add_argument("output", type=Path)
    args = cli.parse_args()
    if args.source.resolve() == args.output.resolve():
        cli.error("the original must remain untouched")
    with args.source.open("rb") as f:
        source = f.read(4 * 1024 * 1024 + 1)
    if len(source) > 4 * 1024 * 1024:
        cli.error("unexpected file size")
    patched = apply(source)
    with args.output.open("xb") as f:
        f.write(patched)
