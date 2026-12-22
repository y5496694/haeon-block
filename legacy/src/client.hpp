#pragma once
#include "world.hpp"
namespace hn {
// Only the game thread touches this state. Platform transports exchange immutable JSON.
struct Client {
    int seq = 0, zone = -1;
    bool survival=false;
    J lastView;
    int bagStamp=-1;
    Input input{};
    void sample(const Input& k) {
        input.side = k.side;
        input.forward = k.forward;
        input.sprint = k.sprint;
        input.jump |= k.jump;
        input.use |= k.use;
        if(survival){
            input.fireHeld=k.fireHeld; input.scopeHeld=k.scopeHeld; input.eHeld=k.eHeld;
            input.gHeld=k.gHeld; input.push=k.push;
            if(std::find(k.buttons.begin(),k.buttons.end(),"LMB")!=k.buttons.end()){
                input.hover=k.hover;
                // Sample before receiving the pending HTTP reply.
                bagStamp=lastView.at("state").integer("bagStamp",-1);
            }else if(k.hover>=0&&bagStamp<0)input.hover=k.hover;
            input.wheel=std::clamp(input.wheel+k.wheel,-8,8);
        }
        for (auto& button : k.buttons)
            if (std::find(input.buttons.begin(), input.buttons.end(), button) == input.buttons.end())
                input.buttons.push_back(button);
    }
    string request(World& w) {
        J keys = J::list();
        for (auto& key : input.buttons)
            if(!survival||(key!="TravelNext"&&key!="Travel"&&key!="Delete"&&key!="Y"&&key!="Yard"&&
                            key!="Story"&&key!="Multi"&&keys.size()<16))keys.push(key);
        J msg{{"move", A{input.side, input.forward}},
              {"jump", input.jump},
              {"use", input.use},
              {"sprint", input.sprint},
              {"buttons", keys},
              {"seq", ++seq}};
        if (!w.local.empty()) msg["look"] = A{w.pitch, w.yaw};
        if(survival){
            msg["holdG"]=input.gHeld; msg["holdE"]=input.eHeld;
            msg["holdScope"]=input.scopeHeld; msg["holdFire"]=input.fireHeld;
            msg["push"]=input.push; msg["hover"]=std::clamp(input.hover,-1,299);
            msg["wheel"]=input.wheel; msg["aspect"]=std::clamp(w.viewportAspect,.41f,3.f);
            if(w.pendingTrade.object()){msg["trade"]=std::move(w.pendingTrade);w.pendingTrade=J{};}
            if(bagStamp>=0)msg["bagStamp"]=bagStamp;
            input.hover=-1;input.wheel=0;bagStamp=-1;
        }
        input.jump = input.use = false;
        input.buttons.clear();
        J request{{"revision", w.data.str("revision")}, {"input", std::move(msg)}};
        if(survival)request["base"]=lastView.integer("frame",-1);
        return request.dump();
    }
    void applyChanges(J& response){
        require(lastView.object()&&lastView.integer("frame")==response.integer("base",-1),
                "Missing previous survival frame");
        auto& delta=response["view"];
        for(auto& [key,field]:delta.members()){
            if(key=="state"||key=="blocks"){
                for(auto& [name,value]:field.members())lastView[key][name]=std::move(value);
            }else lastView[key]=std::move(field);
        }
        if(response.has("partUpdates")){
            auto& parts=lastView["blocks"]["parts"].elements();
            for(auto& entry:response["partUpdates"].elements()){
                auto& row=entry.elements();
                require(row.size()==2&&row[1].object(),"Invalid part update");
                double index=row[0].real(-1);
                require(index>=0&&index<parts.size()&&index==std::floor(index),"Invalid part index");
                parts[size_t(index)]=std::move(row[1]);
            }
        }
        delta=std::move(lastView);
    }
    void receive(World& w, const string& raw) {
        auto response = J::parse(raw);
        auto id = response.str("id");
        if(survival&&response.has("base"))applyChanges(response);
        auto& echo=survival?response.at("view"):response.at("players").at(id);
        require(!id.empty() && echo.integer("ack")==seq,
                "Invalid server acknowledgment");
        w.replicate(response, id);
        if(survival)lastView=std::move(response["view"]);
        zone = response.integer("zone", -1);
    }
};
} // namespace hn
