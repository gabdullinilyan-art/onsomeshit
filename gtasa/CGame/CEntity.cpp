#include "CEntity.h"
#include "CModel.h"

CU REMOVE_REF_TO_ENTITY_FUNC = 0x544280;
CU IS_VALID_FUNC = 0x533310;
CU SET_HEADING_FUNC = 0x43E0C0;
CU GET_HEADING_FUNC = 0x0049D520;
CU UPDATERW_FUNC = 0x446F90;
auto MODEL_INFO_ARRAY = (CModel **)0xA9B0C8;

bool CEntity::teleport( RwV3D pos, bool lockRotate ) {
	return teleport( pos.fX, pos.fY, pos.fZ, lockRotate );
}

bool CEntity::isVehicle() {
	return ( modelID >= 400 && modelID <= 611 );
}

bool CEntity::isPed() {
	return modelID <= 311;
}

bool CEntity::isUnderWater() {
	return this->bUnderwater;
}

bool CEntity::isOnScreen() {
	return this->bOffscreen ^ true;
}

bool CEntity::isValidEntity() {
	typedef bool( __thiscall * CEntity__isPointerValid )( CEntity * _this );
	return ( CEntity__isPointerValid( IS_VALID_FUNC ) )( this );
}

bool CEntity::isVisible() {
	return this->bIsVisible;
}

void CEntity::setVisible( bool visible ) {
	this->bIsVisible = visible;
}

bool CEntity::isUsesCollision() {
	return this->bUsesCollision;
}

bool CEntity::isCollisionProcessed() {
	return this->bCollisionProcessed;
}

void CEntity::setUsesCollision( bool collision ) {
	this->bUsesCollision = collision;
}

bool CEntity::_removeRefsToEntity( int a2 ) {
	typedef bool( __thiscall * CEntity__removeRefToEntity )( CEntity * _this, int a2 );
	return ( CEntity__removeRefToEntity( REMOVE_REF_TO_ENTITY_FUNC ) )( this, a2 );
}

void CEntity::setHeading( float zangle ) {
	typedef void( __thiscall * CEntity__SetHeading )( CEntity * _this, float angle );
	return ( CEntity__SetHeading( SET_HEADING_FUNC ) )( this, zangle * 57.2956 );
}

double CEntity::getHeading() {
	typedef float( __cdecl * CEntity__GetHeading )( CEntity * _this );
	return ( CEntity__GetHeading( GET_HEADING_FUNC ) )( this ) * 0.0175;
}

void CEntity::updateRwMatrix() {
	typedef void( __thiscall * CEntity__UpdateRW_ )( CEntity * _this );
	return ( CEntity__UpdateRW_( UPDATERW_FUNC ) )( this );
}

CModel *CEntity::getModelInfo() {
	return MODEL_INFO_ARRAY[modelID];
}
