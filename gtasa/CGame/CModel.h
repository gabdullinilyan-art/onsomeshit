#ifndef CMODEL_H
#define CMODEL_H

#include "Types.h"

class CModel {
public:
	virtual ~CModel() = 0;
	virtual int AsAtomicModelInfoPtr() = 0;
	virtual void *AsDamageAtomicModelInfoPtr() = 0;
	virtual class CLodAtomicModelInfo *AsLodAtomicModelInfoPtr() = 0;
	virtual int GetModelType() = 0;
	virtual int GetTimeInfo() = 0;
	virtual void Init() = 0;
	virtual void Shutdown() = 0;
	virtual int DeleteRwObject() = 0;
	virtual int GetRwModelType() = 0;
	virtual int CreateInstance_() = 0;
	virtual class RpAtomic *CreateInstance() = 0;
	virtual void SetAnimFile( char * ) = 0;
	virtual void ConvertAnimFileIndex() = 0;
	virtual int GetAnimFileIndex() = 0;

	int ulHashKey;								// 4
	short usNumberOfRefs;						// 8
	short usTextureDictionary;					// 10
	char ucAlpha;								// 12
	char ucNumOf2DEffects;						// 13
	short field_E;								// 14
	char ucDynamicIndex;						// 16
	char field_11;								// 17
	short wFlags;								// 18
	class CColModel *pColModel;					// 20
	float fLodDistanceUnscaled;					// 24
	class RwObject *pRwObject;					// 28
	int ifp;									// 32
};

class CModelVehicle : public CModel {
public:
	void *customPlateMaterial;					// 36
	char customPlateText[8];					// 40
	char field_30;								// 48
	char CustomPlateDesign;						// 49
	char GameName[8];							// 50
	short field_3A;								// 58
	int VehicleType;							// 60
	float WheelScale1;							// 64
	float WheelScale2;							// 68
	short WheelModelID;							// 72
	short VehicleHandlingID;					// 74
	char NumOfDoors;							// 76
	char VehicleList;							// 77
	char VehicleFlags;							// 78
	char WheelUpgradeClass;						// 79
	char NumTimesUsed;							// 80
	short VehicleFreq;							// 82
	int ComponentRules;							// 84
	float SteerAngle;							// 88
	struct CModelVehicleStruct *vehicle_struct; // 92
	int field_60;
	int field_64;
	int field_68;
	int field_6C;
	int field_70;
	int field_74;
	int field_78;
	int field_7C;
	int field_80;
	int field_84;
	int field_88;
	int field_8C;
	int field_90;
	int field_94;
	int field_98;
	int field_9C;
	int field_A0;
	int field_A4;
	int field_A8;
	int field_AC;
	int field_B0;
	int VehicleUpgradePositions[95];
	void *m_pEditableMaterials[32];
	char vehiclePrimaryColours[8];
	char vehicleSecondaryColours[8];
	char vehicleTertiaryColours[8];
	char vehicleQuaternaryColours[8];
	unsigned __int8 NumPossibleColors;
	char lastColourChoice;
	char m_bPrimaryColour;
	char m_bSecondaryColour;
	char m_bTertiaryColour;
	char m_bQuaternaryColour;
	__int16 carMods[18];
	__int16 Paintjobs[5];
	int m_pAnimBlock;
};

struct UpgradePosnDesc {
	RwV3D m_vPosition;
	struct RtQuat {
		RwV3D imag;
		float ereal;
	} m_qRotation;
	int m_dwParentComponentId;
};

struct CModelVehicleStruct {
	RwV3D frontLight;				 // 0
	RwV3D backLight;				 // 12
	RwV3D frontSecondLight;			 // 24
	RwV3D backSecondLight;			 // 36
	RwV3D pedfront;					 // 48
	RwV3D pedback;					 // 60
	RwV3D smoke;					 // 72
	RwV3D engine;					 // 84
	RwV3D gas;						 // 96
	RwV3D hookup;					 // 108
	RwV3D pedarm;					 // 120
	RwV3D misc[4];					 // 132
	UpgradePosnDesc m_aUpgrades[18]; // 180
	void *m_apExtras[6];			 // 756
	char m_nNumExtras;				 // 780
	int m_dwMaskComponentsDamagable; // 784
};

#endif // CMODEL_H
