#include "ImGroup.h"

void ImGroup::draw() {
	ImGui::BeginGroup();
	ImChieldsBase::draw();
	ImGui::EndGroup();
	processEvent();
}
