#include "Props.h"

#include <windows.h>

#include <algorithm>
#include <set>
#include <sstream>
#include <utility>
#include <vector>

namespace {

std::string loadResourceText(WORD id) {
    HMODULE module = GetModuleHandle(nullptr);
    HRSRC resource = FindResource(module, MAKEINTRESOURCE(id), RT_RCDATA);
    if (!resource) {
        return "";
    }
    HGLOBAL data = LoadResource(module, resource);
    if (!data) {
        return "";
    }
    const DWORD size = SizeofResource(module, resource);
    const char* bytes = static_cast<const char*>(LockResource(data));
    if (!bytes || size == 0) {
        return "";
    }
    return std::string(bytes, bytes + size);
}

int faceIndex(const std::string& token, int vertexCount) {
    const size_t slash = token.find('/');
    const std::string number = slash == std::string::npos ? token
                                                          : token.substr(0, slash);
    if (number.empty()) {
        return -1;
    }
    int value = 0;
    try {
        value = std::stoi(number);
    } catch (...) {
        return -1;
    }
    if (value < 0) {
        value = vertexCount + value + 1;
    }
    if (value < 1 || value > vertexCount) {
        return -1;
    }
    return value - 1;
}

PropModel parseObj(const std::string& text, const char* name) {
    PropModel model;
    model.name = name;
    if (text.empty()) {
        return model;
    }

    std::set<std::pair<int, int>> uniqueEdges;
    std::istringstream stream(text);
    std::string line;
    while (std::getline(stream, line)) {
        std::istringstream tokens(line);
        std::string kind;
        if (!(tokens >> kind)) {
            continue;
        }
        if (kind == "v") {
            PropVertex v;
            if (tokens >> v.x >> v.y >> v.z) {
                model.vertices.push_back(v);
            }
        } else if (kind == "f" && !model.vertices.empty()) {
            std::vector<int> indices;
            std::string token;
            while (tokens >> token) {
                const int index = faceIndex(token,
                                            static_cast<int>(model.vertices.size()));
                if (index >= 0) {
                    indices.push_back(index);
                }
            }
            for (size_t i = 0; i < indices.size(); ++i) {
                const int a = indices[i];
                const int b = indices[(i + 1) % indices.size()];
                if (a == b) {
                    continue;
                }
                uniqueEdges.emplace(std::min(a, b), std::max(a, b));
            }
        }
    }

    for (const auto& edge : uniqueEdges) {
        model.edges.push_back(PropEdge{edge.first, edge.second});
    }
    return model;
}

PropModel fallbackCube(const char* name) {
    PropModel model;
    model.name = name;
    const float v = 0.5f;
    model.vertices = {
        {-v, 0.f, -v}, {v, 0.f, -v}, {v, 0.f, v}, {-v, 0.f, v},
        {-v, 2.f, -v}, {v, 2.f, -v}, {v, 2.f, v}, {-v, 2.f, v}
    };
    const int indices[] = {0, 1, 2, 3, 0, 4, 1, 5, 2, 6, 3, 7,
                           4, 5, 6, 7, 0, 1, 1, 2, 2, 3, 3, 0,
                           4, 5, 5, 6, 6, 7, 7, 4};
    for (size_t i = 0; i + 1 < sizeof(indices) / sizeof(indices[0]); i += 2) {
        model.edges.push_back(PropEdge{indices[i], indices[i + 1]});
    }
    return model;
}

}  // namespace

const std::vector<PropModel>& propLibrary() {
    static const std::vector<PropModel> models = [] {
        std::vector<PropModel> result;
        result.push_back(parseObj(loadResourceText(110), "building-block"));
        result.push_back(parseObj(loadResourceText(111), "building-corner"));
        result.push_back(parseObj(loadResourceText(112), "door-brown"));
        for (size_t i = 0; i < result.size(); ++i) {
            if (result[i].vertices.empty()) {
                result[i] = fallbackCube(result[i].name.c_str());
            }
        }
        return result;
    }();
    return models;
}
