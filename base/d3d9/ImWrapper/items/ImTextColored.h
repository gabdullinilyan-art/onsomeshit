#ifndef IMTEXTCOLORED_H
#define IMTEXTCOLORED_H

#include "ImText.h"
#include "../../color.h"

class ImTextColored : public ImText
{
public:
	ImTextColored( std::string_view str, const SRColor &clr = eCdOrange );

	SRColor color;

	static std::deque<ImBase *> fromFormatedString( const std::string &str, SRColor clr = eCdOrange );

protected:
	void draw() override;
};

#endif // IMTEXTCOLORED_H
