#ifndef INPUT_H
#define INPUT_H

#include "game_types.h"

void    InitInput(VirtualJoystick *joy);
void    ResetInput(VirtualJoystick *joy);          /* call on every state change */
void    UpdateInput(VirtualJoystick *joy);
Vector2 GetMoveVector(const VirtualJoystick *joy);
void    DrawVirtualJoystick(const VirtualJoystick *joy);

#endif /* INPUT_H */
