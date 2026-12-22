#include "survival_room.hpp"
#include <emscripten.h>
namespace hn {
static std::unique_ptr<SurvivalRoom> room;
extern "C" EMSCRIPTEN_KEEPALIVE const char* hn(const char* json) {
    static string output;
    try{
        J op=J::parse(json);
        if(op.has("create")){
            room=std::make_unique<SurvivalRoom>(path("/game"),path(""));
            room->seed(op.str("create")=="Yard",op.str("owner"),op.at("snapshot"));
            output=J{{"revision",room->revision()}}.dump();
        }else if(room&&op.has("download"))output=room->exportSlot(op.str("download")).dump();
        else if(room)output=room->advance(op).dump();
        else output=J{{"error","missing room"}}.dump();
    }catch(const std::exception& e){output=J{{"error",e.what()}}.dump();}
    return output.c_str();
}
}
