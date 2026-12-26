#pragma once
#include "pause_menu_models.h"

namespace gtav::pause {
enum class GraphicsFrontendEvent { Confirm, Back, PressY, HoldZR, PageClosed, Leave };

struct GraphicsFrontendFrame {
 bool consumed=false;
 bool refresh=false;
 std::string_view prompt{};
 std::string_view notice{};
 bool allow_leave=false;
};

class GraphicsFrontend {
 public:
  using Dispatch = GraphicsReply (*)(GraphicsCommand, uint32_t);
  explicit GraphicsFrontend(Dispatch dispatch=HandleNativeGraphicsCommand):dispatch_(dispatch){}
  bool confirming() const {return dialog_!=Dialog::None;}
  std::string_view Prompt(uint32_t language) const {
    if(!confirming())return {};
    return LocalizedText(TextKey::UnsavedExit,language);
  }
  GraphicsFrontendFrame Route(Page page, GraphicsFrontendEvent event,
                              uint32_t language, uint32_t held_ms=0) {
    using E=GraphicsFrontendEvent;
    using C=GraphicsCommand;
    if(page!=Page::Graphics || event==E::PageClosed){
      if(confirming())dispatch_(C::CancelLeave,0);
      dialog_=Dialog::None;
      return {};
    }
    C command;
    if(confirming()){
      if(event==E::Confirm)command=C::ConfirmDiscard;
      else if(event==E::Back)command=C::CancelLeave;
      else return {true,false,Prompt(language)};
    }else{
      switch(event){
        case E::PressY:command=C::SaveY;break;
        case E::HoldZR:command=C::RestoreZR;break;
        case E::Back:case E::Leave:command=C::Leave;break;
        default:return {};
      }
    }
    const auto result=dispatch_(command,held_ms);
    const auto old=dialog_;
    dialog_=result.flow==GraphicsFlow::ConfirmLeave?Dialog::Discard:Dialog::None;
    auto key=result.status?GraphicsSaveTextKey(*result.status):std::nullopt;
    return {true,old!=dialog_||result.flow==GraphicsFlow::Refresh,Prompt(language),
            key?LocalizedText(*key,language):std::string_view{},result.flow==GraphicsFlow::AllowLeave};
  }
 private:
  enum class Dialog { None, Discard };
  Dispatch dispatch_;
  Dialog dialog_=Dialog::None;
};
}
