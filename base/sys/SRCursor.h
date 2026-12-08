#ifndef SRCURSOR_H
#define SRCURSOR_H

#include "../llmo/memsafe.h"
#include <SRSignal.hpp>
#include <windows.h>

class SRCursor {
	SRCursor();
	virtual ~SRCursor();

public:
	static SRCursor *Instance();
	static void DeleteInstance();

	virtual void showCursor();
	virtual void showCursor( LPCTSTR cursor );
	virtual void hideCursor();

	virtual void toggleCursor( bool state );
	virtual void toggleCursor( bool state, LPCTSTR cursor );

	virtual bool isCursorShowed();
	virtual bool isCursorHiden();

	virtual bool isLocalCursorShowed();
	virtual bool isLocalCursorHiden();

	virtual bool isShowed();
	virtual bool isHiden();

	virtual void setCursor( LPCTSTR cursor = IDC_ARROW );
	virtual LPCTSTR cursor();

	SRSignal<> onShow;
	SRSignal<> onHide;
	SRSignal<bool> onToggle;
	SRSignal<LPCTSTR> onChange;

private:
	static SRCursor *self;
	LPCTSTR _cursor;
	bool _localState;
};

#endif // SRCURSOR_H
