#ifndef IMBASE_H
#define IMBASE_H

#include <imgui.h>
#include <SRSignal.hpp>

class ImBase {
	friend class ImChieldsBase;
	bool __base_drawable = true;

public:
	virtual ~ImBase() {}

	virtual bool drawable();
	virtual void setDrawable( bool );

	SRSignal< bool > onToggleDrawable;

protected:
	virtual void draw() = 0;
};

#endif // IMBASE_H
