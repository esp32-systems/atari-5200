// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      input.h
//      Purpose :   Keys that aren't the 5200's, gamepads, the mouse, and presses for tests.
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once
#include <stdint.h>
#include <stdbool.h>

void INPInitialise(void);
void INPUpdate(void);                                                               // Call it all the time
void INPFrame(uint32_t frame);                                                      // and this after each frame
bool INPSetPresses(const char *text);                                               // -press. false if it makes no sense
bool INPStartFile(const char *name);                                                // Put in a cartridge that is on the storage, and turn it on
