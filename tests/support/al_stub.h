/*
 * Control surface for the OpenAL stub (al_stub.cpp).
 *
 * The stub also answers skyrocket's openALAvailable(), which in the shipped
 * saver asks whether OpenAL32.dll can be loaded. It says yes by default, so the
 * sound-on path builds an engine as it would on a machine with OpenAL; a case
 * that wants the machine without it switches the answer off for its own
 * duration and back on before it returns.
 */

#ifndef AL_STUB_H
#define AL_STUB_H

namespace alstub {

void setAvailable(bool available);

}  // namespace alstub

#endif
