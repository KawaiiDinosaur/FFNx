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

namespace ff7::field
{
// States of a message window that wait for the OK button, see field_opcode_message_update_loop_630D50
constexpr bool is_dialog_waiting_for_ok(int state)
{
    return state == 4 || state == 6 || state == 11 || state == 13 || state == 14;
}

// Advances a message window while the OK button is held. The game only reacts to a new press of the button.
class DialogHold
{
    int last_state = 0;
    int frames = 0;

  public:
    // Call once per frame. True when the window must see a new press. The delay starts over on every page, so a normal
    // press never skips the next one.
    bool update(int state, bool held, int delay)
    {
        if (state != last_state || !held || !is_dialog_waiting_for_ok(state))
            frames = 0;
        last_state = state;

        if (!held || !is_dialog_waiting_for_ok(state) || ++frames < delay)
            return false;

        frames = 0;
        return true;
    }
};
} // namespace ff7::field
