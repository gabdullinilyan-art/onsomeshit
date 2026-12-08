#ifndef IMWITHEVENT_H
#define IMWITHEVENT_H

#include <SRSignal.hpp>
#include "../../imgui/imgui.h"

class ImWithEvent {
public:
	virtual ~ImWithEvent() {}

protected:
	virtual void processEvent() = 0;
};

#endif // IMWITHEVENT_H
