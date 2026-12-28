/****************************************************************************/
//    This file is part of FFNx                                             //
//                                                                          //
//    FFNx is free software: you can redistribute it and/or modify          //
//    it under the terms of the GNU General Public License as published by  //
//    the Free Software Foundation, either version 3 of the License         //
//                                                                          //
//    FFNx is distributed in the hope that it will be useful,               //
//    but WITHOUT ANY WARRANTY; without even the implied warranty of        //
//    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         //
//    GNU General Public License for more details.                          //
/****************************************************************************/

#pragma once

#include <initializer_list>
#include <stdint.h>

namespace ff7
{
// The WINDOW.BIN shipped with the 2026 rerelease gives M, W, m and w an advance of 8 pixels, but the glyphs used by the
// 1.02 executable are 9 pixels wide, so the next letter is drawn over them. Every other letter advances by its width
// plus 2 pixels. Only tables with this exact defect are changed, so custom fonts keep their own metrics.
inline bool fix_wide_letter_advances(uint8_t *spacing)
{
    constexpr int first_character = ' ';
    constexpr uint8_t broken_advance = 8;
    constexpr uint8_t fixed_advance = 11;

    for (const char letter : {'M', 'W', 'm', 'w'})
        if (spacing[letter - first_character] != broken_advance)
            return false;

    for (const char letter : {'M', 'W', 'm', 'w'})
        spacing[letter - first_character] = fixed_advance;

    return true;
}
} // namespace ff7
