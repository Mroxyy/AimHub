#pragma once

#include "Config.h"

#include <string>

// Nişangah ayarlarini kisa, kopyalanabilir bir koda donusturur.
// Ornek: AH1-VM9q6gYGAgMB
std::string encodeCrosshair(const Config& config);

// Kodu dogrular ve config uzerine uygular. Basarisizsa false dondurur.
bool decodeCrosshair(Config& config, const std::string& code);

// Rastgele bir nişangah uretir ve uygular.
void randomizeCrosshair(Config& config);
