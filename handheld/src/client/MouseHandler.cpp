#include "MouseHandler.h"
#include "player/input/ITurnInput.h"

#ifndef STANDALONE_SERVER
#include "../main_sdl.h"
#endif

MouseHandler::MouseHandler( ITurnInput* turnInput )
:	_turnInput(turnInput)
{}

MouseHandler::MouseHandler()
:	_turnInput(0)
{}

MouseHandler::~MouseHandler() {
}

void MouseHandler::setTurnInput( ITurnInput* turnInput ) {
	_turnInput = turnInput;
}

void MouseHandler::grab() {
	xd = 0;
	yd = 0;

#ifndef STANDALONE_SERVER
	//LOGI("Grabbing input!\n");
	sdl_grab_input(1);
#endif
}

void MouseHandler::release() {
#ifndef STANDALONE_SERVER
	//LOGI("Releasing input!\n");
	sdl_grab_input(0);
#endif
}

void MouseHandler::poll() {
	if (_turnInput != 0) {
		TurnDelta td = _turnInput->getTurnDelta();
		xd = td.x;
		yd = td.y;
	}
}
