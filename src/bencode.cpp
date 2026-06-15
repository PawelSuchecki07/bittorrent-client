#include <string>
#include <vector>
#include <nlohmann/json.hpp>
using json = nlohmann::json;

//deklaracja
std::pair<json,size_t> decodeBencodedText(const std::string& encoded,const size_t& pos = 0);

std::pair<json,size_t> decodeBencodedString(const std::string& encoded, const size_t& pos){
    size_t colon_index = encoded.find(":",pos);
    size_t length = stoll(encoded.substr(pos,colon_index-pos));
    size_t ate = colon_index + length-pos+1;

    return {json(encoded.substr(colon_index+1,length)), ate};
};



std::pair<json,size_t> decodeBencodedInteger(const std::string& encoded, const size_t& pos){
    size_t ate = encoded.find("e",pos)-pos+1;
    int64_t number = stoll(encoded.substr(pos+1,ate-1));
    return {json(number),ate};
}

std::pair<json,size_t> decodeBencodedDict(const std::string& encoded, const size_t& pos_global){
    json dict = json::object();
    size_t pos = pos_global+1;
    while(encoded[pos]!='e'){
        auto key_result = decodeBencodedString(encoded, pos);
        pos += key_result.second;
        std::string key = key_result.first.get<std::string>();

        auto val_result = decodeBencodedText(encoded, pos);
        pos += val_result.second;

        dict[key] = val_result.first;
    }
    return {dict, pos-pos_global+1};
}


std::pair<json,size_t> decodeBencodedList(const std::string& encoded, const size_t& pos_global){
    size_t pos = pos_global+1;
    json list = json::array();
    while(encoded[pos]!='e'){
        std::pair<json,size_t> result = decodeBencodedText(encoded, pos);
        pos += result.second;
        list.push_back(result.first);   
    }


    return {list,pos-pos_global+1};
}
    



std::pair<json,size_t> decodeBencodedText(const std::string& encoded,const size_t& pos){
    json decoded;
    std::pair<json,size_t> result;
    if(encoded[pos] == 'l'){
         //list
        result = decodeBencodedList(encoded, pos);
    }else if(isdigit(encoded[pos])){
        //string
        result = decodeBencodedString(encoded, pos);
    }else if(encoded[pos] == 'i'){
        //int
        result = decodeBencodedInteger(encoded, pos);
    } else if(encoded[pos] == 'd'){
        result = decodeBencodedDict(encoded, pos);
    } else return {json("ERROR"),0};

    return {json(result.first), result.second};

}