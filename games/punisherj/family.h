// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// The Punisher's Japanese release (punisherj) as one of the games made from its program, whose sources it builds
// (games/punisher/src; places.h there): where the places those sources name are in this game. Its work RAM is the USA
// release's, variable for variable, so only places in the ROM are listed.
#pragma once

#include <array>
#include <cstdint>

namespace cps2recomp::punisher::family {

struct Place {
    uint32_t punisher, here;
};
inline constexpr Place kPlaceList[] = {
    // places: begin (tools/places.py; a line ending "by hand" is kept)
    {0x000FA8, 0x000FA8}, // an instruction, 6 on alike
    {0x000FEC, 0x000FEC}, // an instruction, 6 on alike
    {0x003C96, 0x003C96}, // the same bytes at the same place
    {0x00421E, 0x00421E}, // the same bytes at the same place
    {0x005B08, 0x005B08}, // the same bytes at the same place
    {0x005B10, 0x005B10}, // the same bytes at the same place
    {0x006848, 0x006848}, // an instruction, 24 on alike
    {0x006A4E, 0x006A4E}, // an instruction, 18 on alike
    {0x007B90, 0x007B90}, // the same entry of a jump table, 24 on alike
    {0x007C76, 0x007C76}, // an instruction, 2 on alike
    {0x008330, 0x008330}, // an instruction, 24 on alike
    {0x008464, 0x008464}, // an instruction, 24 on alike
    {0x008666, 0x008666}, // an instruction, 24 on alike
    {0x00A0D4, 0x00A0D4}, // an instruction, 24 on alike
    {0x00A22E, 0x00A22E}, // an instruction, 24 on alike
    {0x00A33E, 0x00A33E}, // an instruction, 24 on alike
    {0x00A4E4, 0x00A4E4}, // an instruction, 24 on alike
    {0x00B8C4, 0x00B8C4}, // the same bytes at the same place
    {0x00B8CA, 0x00B8CA}, // the same bytes at the same place
    {0x00BA04, 0x00BA04}, // the same bytes at the same place
    {0x00BA0A, 0x00BA0A}, // the same bytes at the same place
    {0x00BB06, 0x00BB06}, // the same bytes at the same place
    {0x00BF42, 0x00BF42}, // the same bytes at the same place
    {0x00C022, 0x00C022}, // the same bytes at the same place
    {0x00E3E6, 0x00E3E6}, // the same bytes at the same place
    {0x010AEA, 0x010AEA}, // the same bytes at the same place
    {0x010AF6, 0x010AF6}, // the same bytes at the same place
    {0x014C94, 0x014C94}, // the same bytes, once only
    {0x014C9E, 0x014C9E}, // the same bytes, once only
    {0x014F68, 0x014F68}, // the same bytes at the same place
    {0x014FCC, 0x014FCC}, // the same bytes at the same place
    {0x0150D0, 0x0150D0}, // an instruction, 18 on alike
    {0x0151BE, 0x0151BE}, // a table between two that moved alike (the same bytes)
    {0x0151EC, 0x0151EC}, // the same bytes, once only
    {0x015272, 0x015272}, // an instruction, 7 on alike
    {0x0152A6, 0x0152A6}, // an instruction, 7 on alike
    {0x015320, 0x015320}, // an instruction, 13 on alike
    {0x015328, 0x015328}, // an instruction, 11 on alike
    {0x015354, 0x015354}, // an instruction, 16 on alike
    {0x015362, 0x015362}, // an instruction, 12 on alike
    {0x0153E0, 0x0153E0}, // an instruction, 9 on alike
    {0x0153E8, 0x0153E8}, // an instruction, 7 on alike
    {0x015436, 0x015436}, // an instruction, 9 on alike
    {0x01543E, 0x01543E}, // an instruction, 7 on alike
    {0x0154C2, 0x0154C2}, // an instruction, 14 on alike
    {0x0154CA, 0x0154CA}, // an instruction, 12 on alike
    {0x015522, 0x015522}, // an instruction, 16 on alike
    {0x015530, 0x015530}, // an instruction, 12 on alike
    {0x015588, 0x015588}, // an instruction, 19 on alike
    {0x015600, 0x015600}, // an instruction, 19 on alike
    {0x0156AE, 0x0156AE}, // an instruction, 14 on alike
    {0x0156B6, 0x0156B6}, // an instruction, 12 on alike
    {0x015706, 0x015706}, // an instruction, 16 on alike
    {0x015714, 0x015714}, // an instruction, 12 on alike
    {0x01582C, 0x01582C}, // the same bytes, once only
    {0x015896, 0x015896}, // the same bytes, once only
    {0x015902, 0x015902}, // the same bytes, once only
    {0x015920, 0x015920}, // a table between two that moved alike (the same bytes)
    {0x01593A, 0x01593A}, // the same bytes, once only
    {0x01595C, 0x01595C}, // the same bytes, once only
    {0x01597A, 0x01597A}, // the same bytes, once only
    {0x015994, 0x015994}, // the same bytes, once only
    {0x0159A0, 0x0159A0}, // the same bytes at the same place
    {0x015A24, 0x015A24}, // an instruction, 8 on alike
    {0x015A58, 0x015A58}, // an instruction, 8 on alike
    {0x015A8E, 0x015A8E}, // an instruction, 8 on alike
    {0x015AC2, 0x015AC2}, // an instruction, 8 on alike
    {0x015AF8, 0x015AF8}, // an instruction, 9 on alike
    {0x015B30, 0x015B30}, // an instruction, 9 on alike
    {0x016036, 0x016036}, // a table between two that moved alike (the same bytes)
    {0x016144, 0x016144}, // a table between two that moved alike (the same bytes)
    {0x016172, 0x016172}, // the same bytes, once only
    {0x0161BC, 0x0161BC}, // the same bytes, once only
    {0x0161EA, 0x0161EA}, // the same bytes, once only
    {0x016274, 0x016274}, // a table between two that moved alike (the same bytes)
    {0x0162A8, 0x0162A8}, // the same bytes, once only
    {0x0162F8, 0x0162F8}, // the same bytes, once only
    {0x01632C, 0x01632C}, // the same bytes, once only
    {0x0163AA, 0x0163AA}, // the same bytes, once only
    {0x0163B2, 0x0163B2}, // the same bytes, once only
    {0x0163DE, 0x0163DE}, // the same bytes, once only
    {0x0163EA, 0x0163EA}, // the same bytes, once only
    {0x016438, 0x016438}, // the same bytes, once only
    {0x01643E, 0x01643E}, // the same bytes, once only
    {0x016468, 0x016468}, // the same bytes, once only
    {0x016476, 0x016476}, // the same bytes, once only
    {0x0164F8, 0x0164F8}, // a table between two that moved alike (the same bytes)
    {0x016500, 0x016500}, // a table between two that moved alike (the same bytes)
    {0x01654E, 0x01654E}, // the same bytes, once only
    {0x016556, 0x016556}, // the same bytes, once only
    {0x0165AC, 0x0165AC}, // the same bytes, once only
    {0x0165B4, 0x0165B4}, // the same bytes, once only
    {0x016616, 0x016616}, // the same bytes, once only
    {0x01661E, 0x01661E}, // the same bytes, once only
    {0x0166A6, 0x0166A6}, // a table between two that moved alike (the same bytes)
    {0x0166AE, 0x0166AE}, // a table between two that moved alike (the same bytes)
    {0x016706, 0x016706}, // the same bytes, once only
    {0x016714, 0x016714}, // the same bytes, once only
    {0x016776, 0x016776}, // the same bytes, once only
    {0x01677E, 0x01677E}, // the same bytes, once only
    {0x0167DA, 0x0167DA}, // the same bytes, once only
    {0x0167E8, 0x0167E8}, // the same bytes, once only
    {0x01684E, 0x01684E}, // the same bytes, once only
    {0x0168D8, 0x0168D8}, // the same bytes, once only
    {0x01698E, 0x01698E}, // a table between two that moved alike (the same bytes)
    {0x016996, 0x016996}, // a table between two that moved alike (the same bytes)
    {0x0169E6, 0x0169E6}, // the same bytes, once only
    {0x0169F4, 0x0169F4}, // the same bytes, once only
    {0x016A6A, 0x016A6A}, // the same bytes, once only
    {0x016A72, 0x016A72}, // the same bytes, once only
    {0x016AC2, 0x016AC2}, // the same bytes, once only
    {0x016AD0, 0x016AD0}, // the same bytes, once only
    {0x016C3C, 0x016C3C}, // the same bytes, once only
    {0x016C5E, 0x016C5E}, // a table between two that moved alike (the same bytes)
    {0x016C78, 0x016C78}, // the same bytes, once only
    {0x016C9A, 0x016C9A}, // the same bytes, once only
    {0x016CBC, 0x016CBC}, // the same bytes, once only
    {0x016CD6, 0x016CD6}, // the same bytes, once only
    {0x016D12, 0x016D12}, // the same bytes, once only
    {0x016D34, 0x016D34}, // the same bytes, once only
    {0x016D4E, 0x016D4E}, // the same bytes, once only
    {0x016D70, 0x016D70}, // the same bytes, once only
    {0x016D92, 0x016D92}, // the same bytes, once only
    {0x016DAC, 0x016DAC}, // the same bytes, once only
    {0x01726C, 0x01726C}, // the same bytes at the same place
    {0x01739A, 0x01739A}, // the same bytes at the same place
    {0x0173A6, 0x0173A6}, // the same bytes at the same place
    {0x017DE4, 0x017DE4}, // the same bytes at the same place
    {0x017E92, 0x017E92}, // the same bytes at the same place
    {0x017EA6, 0x017EA6}, // the same bytes at the same place
    {0x017FDA, 0x017FDA}, // the same bytes at the same place
    {0x017FE0, 0x017FE0}, // the same bytes at the same place
    {0x018458, 0x018458}, // the same bytes at the same place
    {0x01847E, 0x01847E}, // the same bytes at the same place
    {0x018484, 0x018484}, // the same bytes at the same place
    {0x0184AA, 0x0184AA}, // the same bytes at the same place
    {0x0185E0, 0x0185E0}, // the same bytes at the same place
    {0x0185E8, 0x0185E8}, // the same bytes at the same place
    {0x0186A6, 0x0186A6}, // the same bytes at the same place
    {0x0186E6, 0x0186E6}, // the same bytes at the same place
    {0x01872A, 0x01872A}, // the same bytes at the same place
    {0x0187C2, 0x0187C2}, // the same bytes at the same place
    {0x01895E, 0x01895E}, // the same bytes at the same place
    {0x018968, 0x018968}, // the same bytes at the same place
    {0x019128, 0x019128}, // the same bytes at the same place
    {0x01916E, 0x01916E}, // the same bytes at the same place
    {0x019948, 0x019948}, // the same bytes at the same place
    {0x019954, 0x019954}, // the same bytes at the same place
    {0x019CC4, 0x019CC4}, // the same bytes at the same place
    {0x019CE2, 0x019CE2}, // the same bytes at the same place
    {0x019E38, 0x019E38}, // the same bytes at the same place
    {0x019E3E, 0x019E3E}, // the same bytes at the same place
    {0x01A412, 0x01A412}, // the same bytes at the same place
    {0x01A418, 0x01A418}, // the same bytes at the same place
    {0x01A458, 0x01A458}, // the same bytes at the same place
    {0x01A49C, 0x01A49C}, // the same bytes at the same place
    {0x01A76A, 0x01A76A}, // the same bytes at the same place
    {0x01A776, 0x01A776}, // the same bytes at the same place
    {0x01AE02, 0x01AE02}, // the same bytes at the same place
    {0x01AE08, 0x01AE08}, // the same bytes at the same place
    {0x01B50E, 0x01B50E}, // the same bytes at the same place
    {0x01B514, 0x01B514}, // the same bytes at the same place
    {0x01C7A6, 0x01C7A6}, // the same bytes at the same place
    {0x01C7CE, 0x01C7CE}, // the same bytes at the same place
    {0x01D18C, 0x01D18C}, // the same bytes at the same place
    {0x01D300, 0x01D300}, // the same bytes at the same place
    {0x01D314, 0x01D314}, // the same bytes at the same place
    {0x01D352, 0x01D352}, // the same bytes at the same place
    {0x01D358, 0x01D358}, // the same bytes at the same place
    {0x01D3DC, 0x01D3DC}, // the same bytes at the same place
    {0x01D3E6, 0x01D3E6}, // the same bytes at the same place
    {0x01D52C, 0x01D52C}, // the same bytes at the same place
    {0x01D538, 0x01D538}, // the same bytes at the same place
    {0x01D700, 0x01D700}, // the same bytes at the same place
    {0x01D718, 0x01D718}, // the same bytes at the same place
    {0x01D746, 0x01D746}, // the same bytes at the same place
    {0x01D74C, 0x01D74C}, // the same bytes at the same place
    {0x01D76C, 0x01D76C}, // the same bytes at the same place
    {0x01D790, 0x01D790}, // the same bytes at the same place
    {0x01DCC6, 0x01DCC6}, // the same bytes at the same place
    {0x01DCDA, 0x01DB38}, // the same instructions, what they name moved // by hand
    {0x01DD0A, 0x01DD0A}, // the same bytes at the same place
    {0x01DD28, 0x01DD28}, // the same bytes at the same place
    {0x01DF24, 0x01DF24}, // the same bytes at the same place
    {0x01DF2A, 0x01DF2A}, // the same bytes at the same place
    {0x01DFA4, 0x01DFA4}, // the same bytes at the same place
    {0x01DFB8, 0x01E1A0}, // the same instructions, what they name moved // by hand
    {0x01DFE8, 0x01DFE8}, // the same bytes at the same place
    {0x01E00E, 0x01E00E}, // the same bytes at the same place
    {0x01E26E, 0x01E26E}, // the same bytes at the same place
    {0x01E274, 0x01E274}, // the same bytes at the same place
    {0x01E3D4, 0x01E3D4}, // the same bytes at the same place
    {0x01E3DA, 0x01E3DA}, // the same bytes at the same place
    {0x01E3E8, 0x01E3E8}, // the same bytes at the same place
    {0x01E406, 0x01E406}, // the same bytes at the same place
    {0x01E81E, 0x01E81E}, // the same bytes at the same place
    {0x01E824, 0x01E824}, // the same bytes at the same place
    {0x01FE0C, 0x01FE0C}, // the same bytes at the same place
    {0x01FE74, 0x01FE74}, // the same bytes at the same place
    {0x0203CE, 0x0203CE}, // the same bytes at the same place
    {0x0203DC, 0x0203DC}, // the same bytes at the same place
    {0x02075E, 0x02075E}, // an instruction, 24 on alike
    {0x02077A, 0x02077A}, // an instruction, 24 on alike
    {0x0207A0, 0x0207A0}, // an instruction, 23 on alike
    {0x020824, 0x020824}, // the same bytes at the same place
    {0x02082A, 0x02082A}, // the same bytes at the same place
    {0x02083C, 0x02083C}, // the same bytes at the same place
    {0x020842, 0x020842}, // the same bytes at the same place
    {0x020CEC, 0x020CEC}, // the same bytes at the same place
    {0x020CF2, 0x020CF2}, // the same bytes at the same place
    {0x020E6E, 0x020E6E}, // the same bytes at the same place
    {0x020E74, 0x020E74}, // the same bytes at the same place
    {0x020EB0, 0x020EB0}, // the same bytes at the same place
    {0x020EC6, 0x020EC6}, // the same bytes at the same place
    {0x020ED0, 0x020ED0}, // the same bytes at the same place
    {0x020EDE, 0x020EDE}, // the same bytes at the same place
    {0x02120E, 0x02120E}, // the same bytes at the same place
    {0x021214, 0x021214}, // the same bytes at the same place
    {0x021228, 0x021228}, // the same bytes at the same place
    {0x02122E, 0x02122E}, // the same bytes at the same place
    {0x02125E, 0x02125E}, // the same bytes at the same place
    {0x021264, 0x021264}, // the same bytes at the same place
    {0x02282C, 0x02282C}, // the same bytes at the same place
    {0x022832, 0x022832}, // the same bytes at the same place
    {0x0228B2, 0x0228B2}, // the same bytes at the same place
    {0x0228BA, 0x0228BA}, // the same bytes at the same place
    {0x024BFC, 0x024BFC}, // the same bytes at the same place
    {0x024C2E, 0x024C2E}, // the same bytes at the same place
    {0x024C42, 0x024C42}, // the same bytes at the same place
    {0x024CF8, 0x024CF8}, // the same bytes at the same place
    {0x024D36, 0x024D36}, // the same bytes at the same place
    {0x024D60, 0x024D60}, // the same bytes at the same place
    {0x024D80, 0x024D80}, // the same bytes at the same place
    {0x024D86, 0x024D86}, // the same bytes at the same place
    {0x024DB6, 0x024DB6}, // the same bytes at the same place
    {0x024DC4, 0x024DC4}, // the same bytes at the same place
    {0x024DF4, 0x024DF4}, // the same bytes at the same place
    {0x024DFA, 0x024DFA}, // the same bytes at the same place
    {0x02652E, 0x02652E}, // the same bytes, once only
    {0x02654E, 0x02654E}, // the same bytes, once only
    {0x0267F6, 0x0267F6}, // the same bytes at the same place
    {0x0267FE, 0x0267FE}, // the same bytes at the same place
    {0x0300C6, 0x0300C6}, // the same bytes, once only
    {0x04B59E, 0x04B59E}, // the same bytes, once only
    {0x06FC76, 0x06FC76}, // the same bytes, once only
    {0x07B842, 0x07B842}, // the same bytes at the same place
    {0x07B856, 0x07B856}, // the same bytes at the same place
    {0x07BCB4, 0x07BCB4}, // the same bytes at the same place
    {0x07BCD4, 0x07BCD4}, // the same bytes at the same place
    {0x096378, 0x096378}, // the same bytes, once only
    {0x096382, 0x096382}, // the same bytes, once only
    {0x0963B0, 0x0963B0}, // the same bytes, once only
    {0x0963FC, 0x0963FC}, // the same code; the LEA before it names its own table (0B763A, not 0B7514): by hand
    {0x096868, 0x096868}, // the same bytes, once only
    {0x09A3CE, 0x09A3CE}, // the same bytes at the same place
    {0x09A3DE, 0x09A3DE}, // the same bytes at the same place
    {0x09BF90, 0x09BF90}, // the same bytes at the same place
    {0x09C22C, 0x09C22C}, // the same bytes at the same place
    {0x09C790, 0x09C790}, // the same bytes at the same place
    {0x09C7D0, 0x09C7D0}, // the same bytes at the same place
    {0x09C81E, 0x09CA84}, // the same instructions, what they name moved // by hand
    {0x0A84CC, 0x0A84CC}, // an instruction, 4 on alike
    {0x0A8FAE, 0x0A8FAE}, // an instruction, 11 on alike
    {0x0A8FDA, 0x0A8FDA}, // an instruction, 11 on alike
    {0x0A9006, 0x0A9006}, // an instruction, 11 on alike
    {0x0A9032, 0x0A9032}, // an instruction, 11 on alike
    {0x0AE160, 0x0AE286}, // the same instructions (0x126 further on) // by hand
    {0x0AE162, 0x0AE288}, // the same instructions (0x126 further on) // by hand
    {0x0AE198, 0x0AE2BE}, // the same instructions (0x126 further on) // by hand
    {0x0AE19A, 0x0AE2C0}, // the same instructions (0x126 further on) // by hand
    {0x0AE1BC, 0x0AE2E2}, // the same instructions (0x126 further on) // by hand
    {0x0AE1BE, 0x0AE2E4}, // the same instructions (0x126 further on) // by hand
    {0x0AE20C, 0x0AE332}, // the same instructions (0x126 further on) // by hand
    {0x0AE23C, 0x0AE362}, // the same instructions (0x126 further on) // by hand
    {0x0AE2A8, 0x0AE3CE}, // the same instructions (0x126 further on) // by hand
    {0x0AE2D2, 0x0AE3F8}, // the same instructions (0x126 further on) // by hand
    {0x0AE2E0, 0x0AE406}, // the same instructions (0x126 further on) // by hand
    {0x0AE99E, 0x0AEAC4}, // the same instructions (0x126 further on) // by hand
    {0x0AEC9C, 0x0AEDC2}, // the same instructions (0x126 further on) // by hand
    {0x108C30, 0x108C30}, // a place the code names so (1/1)
    {0x109C10, 0x109C10}, // a place the code names so (1/1)
    {0x111384, 0x111384}, // a place the code names so (1/1)
    {0x1123FA, 0x1123FA}, // a place the code names so (1/1)
    // places: end
};
inline constexpr auto kPlaces = std::to_array(kPlaceList);

} // namespace cps2recomp::punisher::family
