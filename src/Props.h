#pragma once

#include <string>
#include <vector>

// Cok basit OBJ alt kumesi: sadece kose noktalari (v) ve kenarlar (f).
// Garip kutuphane yok; modeller exe icine RCDATA olarak gomulur.
struct PropVertex {
    float x = 0.f;
    float y = 0.f;
    float z = 0.f;
};

struct PropEdge {
    int a = 0;
    int b = 0;
};

struct PropModel {
    std::string name;
    std::vector<PropVertex> vertices;
    std::vector<PropEdge> edges;
};

// Gomulu modeller ilk cagirida okunur. Kaynak bulunamazsa yedek bir kup
// uretilir; boylece testler de ayni arayuzu kullanabilir.
const std::vector<PropModel>& propLibrary();
