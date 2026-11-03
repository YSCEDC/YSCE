#ifndef FSENVIRONMENT_IS_INCLUDED
#define FSENVIRONMENT_IS_INCLUDED

#include <ysclass.h>
#include <ysclass11.h>
#include "fsdef.h"
//#include "fslattice.h" //what is in lattice again?
//#include "fsexistence.h"
//#include "fssimulation.h"
#include "fsfield.h"
#include "ysscenery.h"
class FsEnvironmentNew
{
	class FsWind
	{
		YsVec3 speed;
		YsVec3 gust;
		double prevTime;
		YsVec3 prevSpeed;
		YsVec3 prevGust;
		double nextTime;
		YsVec3 nextSpeed;
		YsVec3 nextGust;

		double gustTimer;
	};

	class FsEnvironmentVolume
	{
		int id;
		FsVisualSrf vol;
		YsString name; //may not be necessary
		YsVec3 gravity;
		YsColor localFog;
		FsWind localWind;
	};

	YsColor lightColor; //variable name requires US spelling "color" for consistency
	YsVec3 lightDirection;

	YsColor hazeCol; //Haze colour (distant atmosphere)
	YsColor fogCol; //Fog colour (local fog)

	YsColor skyNoonZenith; //Sky colour at zenith at sea level at noon
	YsColor skyNoonHorizon; //Sky colour at horizon at noon
	YsColor skyNightZenith;
	YsColor skyNightHorizon;
	YsColor sunsetHorizon; //sunset horizon colour - could be derived from sunCol, noonHorizon, and nightHorizon, but that's less flexible
	

	YsColor sunCol; //Sun colour - sun/sunlight colour at sea level

	FsWind globalWind; //Wind
	//Humidity
	//Temperature/pressure
	
	//Cloud handling

};

#endif