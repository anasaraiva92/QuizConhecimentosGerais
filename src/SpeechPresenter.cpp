#include "SpeechPresenter.h"
namespace quiz {
PresentationResult SpeechPresenter::present(const Message& message,bool enabled){
 const bool written=console_.present(message);
 const auto text=MessagePresenter::format(message);
 if(!enabled || !speech_ || text.empty()) return {written,false,ERROR_SUCCESS};
 try {return {written,true,speech_(text)};} catch(...) {return {written,true,ERROR_GEN_FAILURE};}
}
}