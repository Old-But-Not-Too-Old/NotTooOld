// Unfolded panel of a Seq* module (SeqMousePanel.inc), kept in the patch. VCV Rack only.
#pragma once
#include "PanelFold.hpp"
#include <jansson.h>

struct SeqFoldState {
    bool open = false, loaded = false;
    int64_t id = -1;                     // module it was saved for
    std::vector<panelfold::Pushed> pushed;

    void toJson(json_t* root) const {
        if (!open) return;
        json_t* f = json_object();
        json_object_set_new(f, "id", json_integer(id));
        json_t* a = json_array();
        for (const panelfold::Pushed& p : pushed) json_array_append_new(a, json_pack("[I,i,i]", (json_int_t)p.id, p.dx, p.rel));
        json_object_set_new(f, "pushed", a);
        json_object_set_new(root, "unfolded", f);
    }
    void fromJson(json_t* root) {
        json_t* f = json_object_get(root, "unfolded");
        open = f != nullptr;
        loaded = true;
        id = f ? json_integer_value(json_object_get(f, "id")) : -1;
        pushed.clear();
        json_t* a = f ? json_object_get(f, "pushed") : nullptr;
        for (size_t i = 0; a && i < json_array_size(a); i++) {
            json_t* e = json_array_get(a, i);
            pushed.push_back(panelfold::Pushed{(int64_t)json_integer_value(json_array_get(e, 0)),
                (int)json_integer_value(json_array_get(e, 1)), (int)json_integer_value(json_array_get(e, 2))});
        }
    }
};
