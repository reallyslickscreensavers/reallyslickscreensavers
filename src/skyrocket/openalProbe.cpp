/*
 * Copyright (C) 2026  Really Slick Screensavers contributors
 *
 * This file is part of Skyrocket.
 *
 * Skyrocket is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published
 * by the Free Software Foundation; either version 2 of the License,
 * or (at your option) any later version.
 *
 * Skyrocket is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */


// Whether OpenAL can be used on this machine.
//
// OpenAL32.dll is not part of Windows, and skyrocket is linked against it with
// /DELAYLOAD, so the import is only resolved by the first call into it. Asking
// here first, and never constructing a SoundEngine when the answer is no, is
// what lets the saver start and run silently on a machine without OpenAL
// instead of failing to load at all.
//
// Kept in a translation unit of its own so the test harness, which links an
// OpenAL stub rather than the real library, can supply its own answer.

#include "soundEngine.h"


bool openALAvailable(){
	// Loaded once and deliberately never freed: the delay-load helper resolves
	// the al* entry points against this same module for the life of the process.
	static const HMODULE library = LoadLibrary(TEXT("OpenAL32.dll"));
	return library != NULL;
}
