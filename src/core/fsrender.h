#ifndef FSRENDER_IS_INCLUDED
#define FSRENDER_IS_INCLUDED

//Util stuff
#define FSSIMPLEWINDOW_DONT_INCLUDE_OPENGL_HEADERS
#include <fssimplewindow.h>

#include <ysclass.h>
#include <ysclass11.h>
#include "fs.h"
#include "fsdef.h"
#include "fsconfig.h"
#include "fswindow.h"
#include <ysunitconv.h>
#include <fsrunloop.h>
#include <fscamera.h>
#include <fspluginmgr.h>

//GUI stuff
#include <fsgui.h>
#include "fsguiinfltdlg.h"
#include "fssubmenu.h"
#include "fsconsole.h"
//#include "fschoose.h"
#include "fsguiselectiondialogbase.h"
#include <fsguifiledialog.h>
#include "fsfontrenderer.h"
#include "fstextresource.h"
#include "ysbitmap.h"

//Instruments
#include "fsradar.h"
#include "fsinstreading.h"
#include "fsinstpanel.h"
#include "fshud2.h"
#include "fscontrol.h"

//Drawing all things
#include <ysglparticlemanager.h>
#include "fstexturemanager.h"
#include "fsparticle.h"
#include "fsopengl.h"
#include "fsexplosion.h"
#include "fsfield.h"
#include "ysscenery.h"

//These are only here until fsenvironment built out
//#include "fsenvironment.h"
#include "fscloud.h" 
#include "fsgroundsky.h"
#include "fsatmosphere.h"
#include "fsweather.h"



class FsRender : public FsViewPort
{
public:
	mutable YsThreadPool threadPool;

	class FsRunLoop* runLoop;
	const FsField* field;
	FsSimulation* sim;
	FsCamera* camera;
	FsFlightConfig* cfgPtr;
	FsFlightControl* userInput;
	YsVec2 windowSize;

	FsWeather* weather;
	FSENVIRONMENT day; //Right now FSENVIRONMENT is just day/night
	FsSolidClouds* cloud3d;
	FsClouds* cloud2d;
	FsGroundSky* groundSky;

	FsWeaponHolder* bulletHolder;
	FsExplosionHolder* explosionHolder;
	FsParticleStore* particleStore;
	YsGLParticleManager partMan;

	FsHeadUpDisplay* hud; //2d HUD
	FsHud2* hud2; //3d HUD
	FsCockpitIndicationSet cockpitIndicationSet;
	

	double colorScale; //interim variable while lightColor not implemented
	YsColor fogColor;
	YsVec3 lightDirection;
	YsColor lightColor;
	YsColor skyColor;
	YsColor gndColor;
	YsColor horizonColor;
	YSBOOL gndSpecular;

	mutable int nFrameForFpsCount;
	mutable YSSIZE_T lastFpsUpdateTime, nextFpsUpdateTime;
	mutable double fps;

	int instDrawSwitch;

	FsRender();
	void RenderFrame(FsRunLoop* runLoopIn); //the only function called from fsrunloop. Handle multithreading and all decisions
	void InitializeSimulationFrame(void);

	void DrawMenuFrame(); //Draw main canvas, flight setup, all settings dialogs, etc
	void DrawNetworkMenuFrame(YSBOOL isHost); //Server dialog
	void DrawSimulationFrame(); //draw gameworld
	void DrawEditorFrame(); //For future integration of Scenedit and PolyCrest

	void DrawViewPort(int detail, FsViewPort& viewPort); //pull from SimDrawScreen. One thread for each viewport. Multithread for all drawings inside here
	void DrawViewPortZBuffer(FsViewPort& viewPort, FsProjection& proj); //SimDrawScreenZBufferSensitive. Reversed Z buffer might eliminate this
	FsProjection PrepareProjection(FsViewPort &viewPort, double nearZ, double farZ); //for now, merge SimDrawPrepare, SimDrawPrepareRange, SimDrawPrepareBackground, SimDrawPrepareNormal
	YSBOOL CheckViewpointInVolume(); //DecideViewpointAndCheckIsInCloud
	void Flush(); //SimDrawFlush

	void DrawSkybox(FsViewPort& viewPort, FsProjection& proj); //SimDrawBackground
	void DrawMapFloor(FsViewPort& viewPort, FsProjection& proj); //SimDrawMap
	void DrawMapContents(FsViewPort& viewPort, FsProjection& proj); //SimDrawField, draw all .fld
	void DrawObject(FsViewPort& viewPort, FsProjection& proj, unsigned int drawFlag);
	void DrawVehicle(FsViewPort& viewPort, FsProjection& proj, unsigned int drawFlag);
	void DrawEnvironment();
	void DrawLightAndShadow();
	void DrawSymbologyLayer(FsViewPort& viewPort, FsProjection& proj); //HUD elements, ist, radar, player circles, etc
	void DrawGUI(); //draw main canvas, tacmap, all dialogs

	//DrawField
	void DrawField(); //Draw individual .fld
	void Draw2dMap(); //all PC2 elements
	void DrawTerrain(); //all elevation grids, srf terrain

	//DrawGround, DrawVehicles
	void DrawExterior(FsViewPort& viewPort); //SimDrawAirplane, SimDrawGround
	void DrawInterior(FsViewPort& viewPort, FsProjection proj); //merge DrawAircraftInterior and DrawGroundInterior, SimDrawForeground

	//DrawWeather, DrawLightAndShadow
	void DrawClouds(FsViewPort& viewPort, FsProjection& proj);
	void DrawFog(); //Currently fog is a renderer-side function with FogOn() toggle
	void CalculateShadow(FsViewPort& viewPort); //SimCalculateShadowMap
	void DrawShadow(FsViewPort& viewPort, FsProjection& proj); //SimDrawShadowMap, SimDrawShadow, SimDrawComplexShadow
	void DrawParticles(FsViewPort& viewPort, FsProjection& proj); //SimDrawScreen. put partman here for all burning particles, debris, etc
	void DrawExplosion(FsViewPort& viewPort);
	void DrawSmoke(); //SimDrawAirplaneVaporSmoke - draw solid, particles, or future volumetric-type
	void DrawVapour(); //SimDrawAirplaneVaporSmoke - eventually volumetric-type vapour. Ultimately, fake volumetric fog should replace smoke, vapour, fog, some cloud

	//DrawSymbologyLayer
	YSBOOL CheckDrawInstrument(FsViewPort& viewPort); //NeedToDrawInstrument, NeedToDrawGameInfo, GetInstrumentDrawSwitch
	YSBOOL CheckDrawHUD(FsViewPort& viewPort); //
	YSBOOL CheckDrawPlayerMarker(FsViewPort& viewPort);
	void DrawHud(FsViewPort& viewPort, YsVec3 fakeviewpos, YsAtt3 instViewAtt); //SimDrawForeground, SimDrawHud3d, SimDraw2dVor1, SimDraw2dVor2, SimDraw2dAdf
	void DrawHMD(FsViewPort& viewPort); //for now simplehud, but fixed to camera. All 2d elements
	void DrawInst(YsVec3 fakeviewpos, YsVec3 localviewpos); //SimDrawForeground, SimDrawInstPanel3d
	void DrawRadar(FsViewPort& viewPort); //SimDrawRadar
	void DrawReticles(FsViewPort& viewPort, FsProjection& proj); //SimDrawGunAim, SimDrawBombingAim. Eventually this should probably be part of HUD
	void DrawCautionWarning(); //stall, missile, lockon etc warnings. SimDrawForeground
	void DrawBlackout(FsViewPort& viewPort); //SimDrawBlackout. It is renderer-side
	void DeconflictMarkers(); //move object marker data display so they don't overlap
	void DrawMarker(FsViewPort& viewPort); // SimDrawContainer, target crosses, lock symbology. Draw over HUD or under it? Player choice?

	//DrawGUI
	void DrawFPS();
	void DrawPreFlightScreen(FsViewPort& viewPort); //CenterJoystickDraw()
	void DrawGUIDialog(); //SimDrawGuiDialog
	void DrawTimedMessage(); //SimDrawForeground use systemmessage to display errors as timed message instead of fsstdout.printf()
	void DrawDataOverlay(FsViewPort& viewPort); //SimDrawJoystick, SimDrawForeground for joystick, replay timer, healthbar, and future info
};

//void CenterJoystickDraw(void) const;
//YSBOOL needRedraw;
//void SetNeedRedraw(YSBOOL needRedraw); //looks like this allows drawing after player death. Can probably restructure so it's not necessary
//YSBOOL NeedRedraw(void) const;

//void DrawInNormalSimulationMode(FsSimulation::FSSIMULATIONSTATE simState, YSBOOL demoMode, YSBOOL showTimer, YSBOOL showTimeMarker); //decides what to call based on simstate
//void DrawInClientMode(const class FsClientRunLoop& clientModeRunLoop); //this is in fsnetwork. It's the online console page and calls DrawInNormalSim
//void DrawInServerMode(const class FsServerRunLoop& serverModeRunLoop); //this is in fsnetwork. Online console overlay will eventually go away and be an all-modes tacmap etc
//YSBOOL NeedToDrawInstrument(const FsViewPort& viewPort) const;
//YSBOOL NeedToDrawGameInfo(const FsViewPort& viewPort) const; //decide draw ist or hud
//unsigned int GetInstrumentDrawSwitch(const FsViewPort& viewPort) const; //decide draw ist or hud. How different from drawgameinfo?
//void SimCalculateShadowMap(FsViewPort& callBackVP, YsVec2i drawingAreaSize);
//void SimDrawAllScreen(YSBOOL demoMode, YSBOOL showTimer, YSBOOL showTimeMarker); //update camera, draw mainview, draw subwindow
//void SimDrawScreen(const double& dt, const FsCockpitIndicationSet& cockpitIndicationSet, YSBOOL demoMode, YSBOOL showTimer, YSBOOL showTimeMarker, FsViewPort& viewPort);
//void SimDrawShadowMap(FsViewPort& viewPort);
//void SimDrawGuiDialog(void) const;
//void SimDrawScreenZBufferSensitive(const FsCockpitIndicationSet& cockpitIndicationSet, const class YsGLParticleManager& particleMan, FsViewPort& viewPort, class FsProjection& proj);

//void SimDecideViewpointAndCheckIsInCloud(FsViewPort& viewPort, YsVec2i drawingAreaSize);
//class FsProjection SimDrawPrepare(FsViewPort&);
//class FsProjection SimDrawPrepareBackground(FsViewPort& viewPort);
//class FsProjection SimDrawPrepareRange(FsViewPort& viewPort, const double& nearZ, const double& farZ);
//class FsProjection SimDrawPrepareNormal(FsViewPort& viewPort); // OpenGL Only
//void SimDrawBackground(const FsViewPort& viewPort, const FsProjection& proj) const;
//void SimDrawMap(const FsViewPort& viewPort, const FsProjection& prj, const double& elvMin, const double& elvMax) const;
//void SimDrawJoystick(const FsViewPort& viewPort) const;
//void SimDrawForeground(const FsViewPort& viewPort, const class FsProjection& proj, const FsCockpitIndicationSet& cockpitIndicationSet, YSBOOL demoMode, YSBOOL showTimer, YSBOOL showTimeMarker) const;
//void SimDrawAircraftInterior(const FsViewPort& viewPort, const class FsProjection& proj, const FsAirplane* air, unsigned int instDrawSwitch, const FsCockpitIndicationSet& cockpitIndicationSet) const;
//void SimDrawGroundInterior(const FsViewPort& viewPort, const class FsProjection& proj, const FsGround* gnd, const class FsCockpitIndicationSet& cockpitIndicationSet) const;
//void SimDrawRadar(const FsViewPort& viewPort) const;
//void SimDrawInstPanel3d(const YsVec3& fakeViewPos, const YsVec3& localViewPos, const class FsCockpitIndicationSet& cockpitIndicationSet) const;
//void SimDrawHud3d(const YsVec3& instViewPos, const YsAtt3& instViewAtt, const FsCockpitIndicationSet& ias) const;
//void SimDraw2dVor1(const class FsCockpitIndicationSet& cockpitIndicationSet) const;
//void SimDraw2dVor2(const class FsCockpitIndicationSet& cockpitIndicationSet) const;
//void SimDraw2dAdf(const class FsCockpitIndicationSet& cockpitIndicationSet) const;
//void SimDrawBlackout(const FsViewPort& viewPort) const; //this is in graphics/common /ogl and /d3d
//void SimDrawAirplane(const FsViewPort& viewPort, const class FsProjection& proj, unsigned int drawFlag) const;
//void SimDrawGround(const FsViewPort& viewPort, const class FsProjection& proj, unsigned int drawFlag) const;
//void SimDrawAirplaneVaporSmoke(void) const;
//void SimDrawField(const FsViewPort& viewPort, const class FsProjection& proj) const;
//void SimDrawShadow(FsViewPort& viewPort, const class FsProjection& proj);        // For OpenGL/Direct3D, not for BlueImpulseSDK
//void SimDrawComplexShadow(FsViewPort& viewPort, const class FsProjection& proj); // For OpenGL/Direct3D, not for BlueImpulseSDK
//void SimDrawFlush(void) const;

//void SimDrawContainer(const FsViewPort& viewPort) const;
//void SimDrawCrossDesignator(void) const; //this function doesn't exist

//void SimDrawGunAim(void) const;
//void SimDrawBombingAim(const FsViewPort& viewPort) const;



#endif