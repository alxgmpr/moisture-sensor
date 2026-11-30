#pragma once
/* A freshly swapped-in OTA image stays unconfirmed until the board has proven
 * it can still be updated: Thread attached and one clean sensor sample. If
 * that does not happen within the deadline the board reboots and MCUboot
 * reverts to the previous image. */
void OtaSampleSucceeded();
