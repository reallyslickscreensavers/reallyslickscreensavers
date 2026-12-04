/*
 * Copyright (C) 1999-2010  Terence M. Welsh
 *
 * This file is part of Plasma.
 *
 * Plasma is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published
 * by the Free Software Foundation; either version 2 of the License,
 * or (at your option) any later version.
 *
 * Plasma is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */


// Plasma's module state, in one struct reached through a function-local static
// (Task 6 in docs/MAINTENANCE.md, SonarCloud cpp:S5421). The rationale lives in
// that document; src/starfield/starfieldState.h is the worked example.
//
// The copy constructor is deleted so that "auto s = state()" instead of
// "auto& s = state()" is a compile error rather than a copy whose writes go
// nowhere.
//
// Plasma's three working arrays come to about 32 MB and live in their own
// struct, Buffers, which State only refers to. They must not sit in State
// itself: State has members that start non-zero, so the compiler stores an
// image of the whole object in the executable, and with the arrays inside
// that image plasma.scr grew from 270 KB to 34 MB. Buffers has no initialiser
// anywhere, so it is plain zero-initialised storage that takes no room in the
// file and no memory until a page is first written.

#ifndef PLASMA_STATE_H
#define PLASMA_STATE_H

#ifdef WIN32
#include <Windows.h>
#endif

#include <rsText/rsText.h>

namespace plasmaState {

constexpr int kNumConsts = 18;
constexpr int kTexSize = 1024;

using PositionGrid = float[kTexSize][kTexSize][2];
using ColorGrid = float[kTexSize][kTexSize][3];
using TextureMap = float[kTexSize * kTexSize * 3];

// Keep this free of initialisers, constructors and anything else that would
// stop it being zero-initialised storage; see the note at the top of the file.
struct Buffers {
	PositionGrid position;
	ColorGrid plasma;
	TextureMap plasmamap;
};

// Defined in plasma.cpp, next to state().
Buffers& buffers();

struct State {
	State() = default;
	State(const State&) = delete;
	State& operator=(const State&) = delete;

#ifdef WIN32
	HGLRC hglrc = nullptr;
	HDC hdc = nullptr;
#endif
	int readyToDraw = 0;
	float frameTime = 0.0f;
	float aspectRatio = 0.0f;
	float wide = 0.0f;
	float high = 0.0f;
	float c[kNumConsts] = {};   // constant
	float ct[kNumConsts] = {};  // temporary value of constant
	float cv[kNumConsts] = {};  // velocity of constant

	// The three big arrays, by reference so that they index exactly as they
	// did as members while their storage stays out of this struct.
	PositionGrid& position = buffers().position;
	ColorGrid& plasma = buffers().plasma;
	TextureMap& plasmamap = buffers().plasmamap;

	unsigned int tex = 0;
	int plasmasize = 64;

	// text output. Raw, and never deleted, exactly as it was as a global -
	// migrations are a pure move. Giving plasma a teardown for this is a
	// separate change with its own test.
	rsText* textwriter = nullptr;

	// Parameters edited in the dialog box
	int dZoom = 0;
	int dFocus = 0;
	int dSpeed = 0;
	int dResolution = 0;
};

// Defined in plasma.cpp. External linkage on purpose: the test suite reaches
// the saver's state through this rather than declaring externs of its own.
State& state();

// The guard for the note at the top of the file: State is built into the
// executable byte for byte, so it has to stay small.
static_assert(sizeof(State) < 4096, "plasmaState::State must not hold the working arrays");

}  // namespace plasmaState

#endif
