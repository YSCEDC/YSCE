#include <fsrender.h>

FsRender::FsRender()
{
	runLoop = nullptr;
	sim = nullptr;
	field = nullptr;
	camera = nullptr;
	cfgPtr = nullptr;
	userInput = nullptr;
	weather = nullptr;
	cloud3d = nullptr;
	cloud2d = nullptr;
	groundSky = nullptr;
	bulletHolder = nullptr;
	explosionHolder = nullptr;
	particleStore = nullptr;
	hud = nullptr;
	hud2 = nullptr;

	colorScale = 1.0;
	day = FSDAYLIGHT;
	fps = 0.0;
	gndSpecular = YSFALSE;
	instDrawSwitch = YSFALSE;
	lastFpsUpdateTime = 0.0;
	nFrameForFpsCount = 0;
	nextFpsUpdateTime = 0.0;
}

void FsRender::RenderFrame(FsRunLoop* runLoopIn)
{
	//Must be called at the end of the runLoop cycle, after all calcs are complete
	runLoop = runLoopIn;

	switch (runLoop->GetRunMode())
	{
	default:
	case FsRunLoop::YSRUNMODE_NONE:
	case FsRunLoop::YSRUNMODE_MENU:
	case FsRunLoop::YSRUNMODE_SHOWLANDINGPRACTICEINFO:
		DrawMenuFrame();
		break;
	case FsRunLoop::YSRUNMODE_FLY_REGULAR:
	case FsRunLoop::YSRUNMODE_FLY_DEMOMODE:
	case FsRunLoop::YSRUNMODE_REPLAYRECORD:
	case FsRunLoop::YSRUNMODE_FLY_CLIENTMODE:
	case FsRunLoop::YSRUNMODE_FLY_SERVERMODE:
		FsSimulation::FSSIMULATIONSTATE asd = runLoop->GetSimulationState();
		InitializeSimulationFrame();
		//DrawSimulationFrame();
		break;
	//case YSRUNMODE_EDIT_SCENERY:
	//case YSRUNMODE_EDIT_MESH:
		//DrawEditorFrame();
		//break;
	}
}

void FsRender::InitializeSimulationFrame(void)
{
	//runloop contains world which contains simulation
	sim = runLoop->GetWorld()->GetSimulation();
	camera = sim->GetCamera();
	field = sim->GetField();
	userInput = &sim->GetUserInput();
	cfgPtr = sim->GetConfig();

	int w, h;
	FsGetWindowSize(w, h);
	windowSize.Set(w, h); //is it faster to store locally rather than call every time?

	weather = &sim->GetWeather();
	day = sim->GetEnvironment();
	cloud3d = sim->GetSolidClouds();
	cloud2d = sim->GetFlatClouds();
	groundSky = sim->GetGroundSky();
	gndColor = groundSky->gndCol;
	skyColor = groundSky->skyCol;
	fogColor = weather->GetFogColor();

	bulletHolder = &sim->GetWeaponStore();
	explosionHolder = &sim->GetExplosionStore();
	particleStore = &sim->GetParticleStore();

	sim->GetInstrumentData(cockpitIndicationSet);

	hud = sim->Get2dHud();
	hud2 = sim->Get3dHud();

	FsSimulation::FSSIMULATIONSTATE simState = runLoop->GetSimulationState();
	camera->UpdateCameras(sim);

	switch (simState)
	{
	case FsSimulation::FSSIMSTATE_CENTERJOYSTICK:
		DrawPreFlightScreen(*camera->activeViewPort);
		break;
	case FsSimulation::FSSIMSTATE_INITIALIZE:
		FsClearScreenAndZBuffer(YsBlue());
		break;
	case FsSimulation::FSSIMSTATE_RUNNING:
		DrawSimulationFrame();
		break;
	case FsSimulation::FSSIMSTATE_CHECKCONTINUE:
		//CheckContinueDraw();
		//This draws sim screen and gui dialog like normal, except game waits while loop checks for input in contDlg
		//Can set game to pause and DrawSimulationFrame as usual to approximate this behaviour, but should rewrite this entirely later
		DrawSimulationFrame();
		//YsFlip(sim->pause);
		break;
	case FsSimulation::FSSIMSTATE_TERMINATING:
		FsClearScreenAndZBuffer(YsBlue());
		break;
	case FsSimulation::FSSIMSTATE_OVER:
		FsClearScreenAndZBuffer(YsBlue());
		break;
	}
}

void FsRender::DrawMenuFrame()
{
	//Main canvas
	//Settings etc pages
	//Session (flight) setup screen
	//Landing practice info, mission brief info
}

void FsRender::DrawNetworkMenuFrame(YSBOOL isHost)
{
	//if isHost, draw server console
	//if not isHost, draw client console
}

void FsRender::DrawSimulationFrame()
{
	//gamemode functions (intercept, CAS, etc)
	for (auto addOnPtr : sim->GetExtensionList())
	{
		if (YSOK == addOnPtr->OnDraw(sim))
		{
			return;
		}
	}

	
	FsSelectMainWindow();
	camera->PrepareViewPort(0);
	if (YSTRUE != FsIsMainWindowSplit())
	{
		DrawViewPort(0, *camera->activeViewPort);
	}
	else
	{
		FsSetActiveSplitWindow(0);
		DrawViewPort(0, *camera->activeViewPort);
		FsSetActiveSplitWindow(1);
		DrawViewPort(0, *camera->activeViewPort);
	}

	int i;
	YSBOOL drewSubWindow;

	drewSubWindow = YSFALSE;

	if (FsIsSubWindowOpen(0) == YSTRUE)
	{
		FsSelectSubWindow(0);
		camera->PrepareViewPort(1);
		DrawViewPort(0, *camera->activeViewPort);
		drewSubWindow = YSTRUE;
	}
	if (FsIsSubWindowOpen(1) == YSTRUE)
	{
		FsSelectSubWindow(1);
		camera->PrepareViewPort(2);
		DrawViewPort(0, *camera->activeViewPort);
		drewSubWindow = YSTRUE;
	}

	if (drewSubWindow == YSTRUE)
	{
		FsSelectMainWindow();
		camera->SelectViewPort(0);
	}

	DrawGUI();

	Flush();
}

void FsRender::DrawEditorFrame()
{
}

YSBOOL FsRender::CheckViewpointInVolume()
{
	YSBOOL cl, sc;
	cl = weather->IsInCloudLayer(camera->viewPoint);
	sc = cloud3d->IsInCloud(camera->viewPoint);
	if (cl == YSTRUE || sc == YSTRUE)
	{
		return YSTRUE;
	}
	return YSFALSE;
}

void FsRender::DrawViewPort(int detail, FsViewPort& viewPort)
{
	switch (day)
	{
	case FSNIGHT:
		lightColor.SetDoubleRGB(0.1, 0.1, 0.1);
		horizonColor = YsGrayScale(0.1);
		fogColor.SetDoubleRGB(0.1, 0.1, 0.1);
		colorScale = 0.1;
		gndSpecular = YSFALSE;
		break;
	case FSDAYLIGHT:
		lightColor.SetDoubleRGB(1.0, 1.0, 1.0);
		horizonColor.SetDoubleRGB(0.7, 0.7, 0.7);
		fogColor.SetDoubleRGB(0.6, 0.6, 0.6);
		colorScale = 1.0;
		break;
	}
	partMan.CleanUp();
	particleStore->AddToParticleManager(partMan);

	FsClearScreenAndZBuffer(YsBlack());
	FsSetDirectionalLight(viewPort.viewPoint, cfgPtr->lightSourceDirection, day);

	PrepareProjection(viewPort, 0.1, 30000.0); //SimDrawPrepare(viewPort);


	if (weather->GetFog() == YSTRUE)
	{
		FsFogOn(fogColor, viewPort.fogVisibility);
	}


	if (YSTRUE == FsIsShadowMapAvailable())
	{
		DrawShadow(viewPort, *viewPort.projection);
	}


	auto projTfmBkg = PrepareProjection(viewPort, 10.0, 70000.0);
	DrawSkybox(viewPort, projTfmBkg);

	if (weather->GetFog() == YSTRUE)
	{
		FsFogOff();
	}

	if (cfgPtr->zbuffQuality <= 0)
	{
		auto usedProj = PrepareProjection(viewPort, 0.1, 30000.0);
		DrawViewPortZBuffer(viewPort, usedProj);
	}
	else if (cfgPtr->zbuffQuality == 1)
	{
		auto usedProj = PrepareProjection(viewPort, 200.0, viewPort.projection->farz);
		DrawViewPortZBuffer(viewPort, usedProj);
		usedProj = PrepareProjection(viewPort, viewPort.projection->nearz, 201.0);
		DrawViewPortZBuffer(viewPort, usedProj);
	}
	else if (cfgPtr->zbuffQuality == 2)
	{
		auto usedProj = PrepareProjection(viewPort, 400.0, viewPort.projection->farz);
		DrawViewPortZBuffer(viewPort, usedProj);
		usedProj = PrepareProjection(viewPort, 100.0, 401.0);
		DrawViewPortZBuffer(viewPort, usedProj);
		usedProj = PrepareProjection(viewPort, viewPort.projection->nearz, 101.0);
		DrawViewPortZBuffer(viewPort, usedProj);
	}
	else if (cfgPtr->zbuffQuality >= 3)
	{
		auto usedProj = PrepareProjection(viewPort, 1000.0, viewPort.projection->farz);
		DrawViewPortZBuffer(viewPort, usedProj);
		usedProj = PrepareProjection(viewPort, 500.0, 1001.0);
		DrawViewPortZBuffer(viewPort, usedProj);
		usedProj = PrepareProjection(viewPort, 300.0, 501.0);
		DrawViewPortZBuffer(viewPort, usedProj);
		usedProj = PrepareProjection(viewPort, 100.0, 301.0);
		DrawViewPortZBuffer(viewPort, usedProj);
		usedProj = PrepareProjection(viewPort, viewPort.projection->nearz, 101.0);
		DrawViewPortZBuffer(viewPort, usedProj);
	}

	auto projForeGround = PrepareProjection(viewPort, 0.01, 10000.0);

	DrawInterior(viewPort, projForeGround);
	DrawSymbologyLayer(viewPort, *viewPort.projection);
	DrawBlackout(viewPort);
	
	DrawGUI();
}

void FsRender::DrawViewPortZBuffer(FsViewPort& viewPort, FsProjection& proj)
{
	if (weather->GetFog() == YSTRUE)
	{
		FsFogOn(fogColor, viewPort.fogVisibility);
	}

	DrawMapFloor(viewPort, proj);

	// field.DrawProtectPolygon(viewPort.viewPoint,viewPort.viewAttitude,proj.GetMatrix(),nearZ);

	auto smokeTrailType = cfgPtr->smkType;
	if (cfgPtr->smkType == FSSMKPARTICLE)
	{
		smokeTrailType = FSSMKNULL;
	}
	if (cfgPtr->drawTransparency != YSTRUE || cfgPtr->drawTransparentLater != YSTRUE)
	{
		DrawVehicle(viewPort, proj, FSVISUAL_DRAWALL);
		DrawObject(viewPort, proj, FSVISUAL_DRAWALL);
		bulletHolder->BeginDraw();
		bulletHolder->Draw(
			cfgPtr->drawCoarseOrdinance, viewPort.viewMat, proj.GetMatrix(), cfgPtr->drawTransparentSmoke, smokeTrailType, sim->CurrentTime(), FSVISUAL_DRAWALL);
		bulletHolder->EndDraw();
	}
	else
	{
		DrawVehicle(viewPort, proj, FSVISUAL_DRAWOPAQUE);
		DrawObject(viewPort, proj, FSVISUAL_DRAWOPAQUE);
		bulletHolder->BeginDraw();
		bulletHolder->Draw(
			cfgPtr->drawCoarseOrdinance, viewPort.viewMat, proj.GetMatrix(), cfgPtr->drawTransparentSmoke, smokeTrailType, sim->CurrentTime(), FSVISUAL_DRAWOPAQUE);
		bulletHolder->EndDraw();
	}

	bulletHolder->DrawGunCalibrator();

	YsScenery::numSceneryDrawn = 0;
	DrawMapContents(viewPort, proj);

	weather->DrawCloudLayer(viewPort.viewPoint);  // DrawCloudLayer must come before drawing solid clouds, which may be drawn by particles

	if (cfgPtr->cloudType == FSCLOUDSOLID)
	{
		cloud3d->Draw(day, *weather, viewPort.viewMat, proj.nearz, proj.farz, proj.tanFov);
	}

	if (cfgPtr->drawTransparency == YSTRUE && cfgPtr->drawTransparentLater == YSTRUE)
	{
		DrawVehicle(viewPort, proj, FSVISUAL_DRAWTRANSPARENT);
		DrawObject(viewPort, proj, FSVISUAL_DRAWTRANSPARENT);
		bulletHolder->BeginDraw();
		bulletHolder->Draw(
			cfgPtr->drawCoarseOrdinance, viewPort.viewMat, proj.GetMatrix(), cfgPtr->drawTransparentSmoke, smokeTrailType, sim->CurrentTime(), FSVISUAL_DRAWTRANSPARENT);
		bulletHolder->EndDraw();
	}

	DrawShadow(viewPort, proj);
	
	//particles are drawing with the wrong matrix
	DrawParticles(viewPort, proj); //particleStore.Draw(particleMan);  // Draw before explosion.  Burning fire must not be hidden by semi-transparent smoke sphere.
	DrawExplosion(viewPort); //explosionHolder.Draw(viewPort.viewPoint, cfgPtr->drawTransparency, cfgPtr->useOpenGlListForExplosion);

	DrawVapour();
	DrawSmoke();


	if (weather->GetFog() == YSTRUE)
	{
		FsFogOff();
	}

	if (viewPort.isViewPointInCloud == YSTRUE)
	{
		if (weather->GetFog() == YSFALSE)
		{
			cloud3d->ReduceVisibilityByPolygon(viewPort.viewMat, fogColor, cfgPtr->drawTransparency);
		}
	}

	// #### Draw a wall of quadrilateral in front of the camera if isViewPointInCloud==YSTRUE && (it is Non-OpenGL or fog is off)
}

FsProjection FsRender::PrepareProjection(FsViewPort& viewPort, double closeZ, double awayZ)
{
	//simdrawprep
	int wid, hei, sizx, sizy;

	FsGetWindowSize(wid, hei);
	//wid = windowSize.x();
	//hei = windowSize.y();

	FsProjection prj = *viewPort.projection;

	prj.nearz = closeZ;
	prj.farz = awayZ;

	FsSetSceneProjection(prj);
	FsSetCameraPosition(viewPort.viewPoint, viewPort.viewAttitude, YSTRUE);

	sizx = hei * 4 / 3;
	sizy = hei;
	
	if (viewPort.centerThisCamera == YSFALSE)
	{
		hud->SetAreaByCenter(wid / 2, hei * 2 / 3, sizx * 2 / 3, sizy * 2 / 3);
	}
	else
	{
		hud->SetAreaByCenter(wid / 2, hei / 2, sizx * 2 / 3, sizy * 2 / 3);
	}

	return prj;
}

void FsRender::Flush()
{
	FsSwapBuffers();
	FsPlugInCallWindowBufferSwapped(sim->CurrentTime(), sim);
}

void FsRender::DrawSkybox(FsViewPort& viewPort, FsProjection& proj)
{
	auto gnd = gndColor;
	auto sky = skyColor;
	gnd.SetRf(gnd.Rf() * lightColor.Rf());
	gnd.SetGf(gnd.Gf() * lightColor.Gf());
	gnd.SetBf(gnd.Bf() * lightColor.Bf());

	sky.SetRf(sky.Rf() * lightColor.Rf());
	sky.SetGf(sky.Gf() * lightColor.Gf());
	sky.SetBf(sky.Bf() * lightColor.Bf());

	double farZ = 40000.0; // #### 80000.0 ? 20000.0  What to do with sky sphere?

	FsSetSceneProjection(proj);
	FsSetCameraPosition(viewPort.viewPoint, viewPort.viewAttitude, YSTRUE);

	YSBOOL gndSpecular = YSFALSE; //sim->gndSpecular; //No ground specular for now

	if (weather->GetFog() == YSTRUE)
	{
		groundSky->DrawByFog(viewPort.viewPoint, viewPort.viewAttitude, gnd, sky, horizonColor, farZ, gndSpecular);
	}
	else if (cfgPtr->horizonGradation == YSTRUE)
	{
		groundSky->DrawGradation(viewPort.viewPoint, viewPort.viewAttitude, gnd, sky, horizonColor, farZ, gndSpecular);
	}
	else
	{
		groundSky->DrawCrappy(viewPort.viewPoint, gnd, sky, farZ, gndSpecular);
	}

	// 2016/11/26 To reduce the number of fragments,
	//            DrawGroundMesh only draws pixels where stencil value is equal to zero.
	//            SimDrawMap must increment the stencil value in each pixel.
	{
		int div;
		auto y = viewPort.viewPoint.y();
		if (y > 2700.0)
		{
			div = 4050;
		}
		else if (y > 900.0)
		{
			div = 1350;
		}
		else if (y > 300.0)
		{
			div = 450;
		}
		else if (y > 100.0)
		{
			div = 150;
		}
		else
		{
			div = 50;
		}
		groundSky->DrawGroundMesh(viewPort.viewPoint, viewPort.viewAttitude, gnd, div, gndSpecular, cfgPtr->useOpenGlGroundTexture);
	}
}

void FsRender::DrawMapFloor(FsViewPort& viewPort, FsProjection& proj)
{
	//This only draws samePlaneMapGroup contents
	// >>>> Map and shadow
	YSBOOL drawPset = YSFALSE;
	if (day != FSDAYLIGHT || 
		(cfgPtr->drawLightsInDaylight == YSTRUE &&
		weather->GetFogVisibility() < cfgPtr->drawLightsInDaylightVisibilityThr))
	{
		drawPset = YSTRUE;
	}

	YsScenery::numSceneryDrawn = 0;
	field->CacheMapDrawingOrder();
	field->DrawMapVisual
	(day,
		viewPort.viewPoint, viewPort.viewAttitude, proj.GetMatrix(), 0.0, 0.0, drawPset, sim->CurrentTime(),
		cfgPtr->useOpenGlGroundTexture, cfgPtr->useOpenGlRunwayLightTexture);

	int nGndShadowDrawn, nAirShadowDrawn;
	nGndShadowDrawn = 0;
	nAirShadowDrawn = 0;
	// <<<< Map and shadow
}

void FsRender::DrawMapContents(FsViewPort& viewPort, FsProjection& proj)
{
	//this draws everything except samePlaneMapGroup
	field->DrawVisual(viewPort.viewPoint, viewPort.viewAttitude, proj.GetMatrix(), YSFALSE, cfgPtr->useOpenGlGroundTexture); // forShadowMap=YSFALSE
}

void FsRender::DrawObject(FsViewPort& viewPort, FsProjection& proj, unsigned int drawFlag)
{
	//Ground
	auto& viewPoint = viewPort.viewPoint;
	auto& viewMat = viewPort.viewMat;

	FsGround* seeker;
	seeker = NULL;
	while ((seeker = sim->FindNextGround(seeker)) != NULL)
	{
		if (seeker->IsAlive() == YSTRUE)
		{
			/*if (viewPort.viewMode == FSBOMBINGVIEW &&
				GetPlayerGround() == seeker)
			{
				continue;
			}*/

			if (camera->IsObjectVisible(sim, seeker, *camera->activeViewPort))
			{
				switch (cfgPtr->gndLod)
				{
				case 0: // Default
					if ((seeker->GetPosition() - viewPoint).GetSquareLength() < (seeker->Prop().GetOutsideRadius() * seeker->Prop().GetOutsideRadius()) * 400.0)
					{
						seeker->Draw(0, viewMat, proj.GetMatrix(), viewPoint, drawFlag, sim->CurrentTime());
					}
					else
					{
						seeker->Draw(1, viewMat, proj.GetMatrix(), viewPoint, drawFlag, sim->CurrentTime());
					}
					break;
				case 1: // Always High Quality
					seeker->Draw(0, viewMat, proj.GetMatrix(), viewPoint, drawFlag, sim->CurrentTime());
					break;
				case 2: // Always Coarse
					seeker->Draw(1, viewMat, proj.GetMatrix(), viewPoint, drawFlag, sim->CurrentTime());
					break;
				case 3: // Super-coarse
					seeker->UntransformedCollisionShell().Draw(
						viewMat, proj.GetMatrix(), seeker->GetPosition(), seeker->GetAttitude(), drawFlag);
					break;
				}

				if (seeker->Prop().GetAircraftCarrierProperty() != NULL && seeker->IsAlive() == YSTRUE)
				{
					FsAircraftCarrierProperty::BeginDrawArrestingWire();
					seeker->Prop().GetAircraftCarrierProperty()->DrawBridge(viewMat);
					seeker->Prop().GetAircraftCarrierProperty()->DrawArrestingWire(colorScale);
					FsAircraftCarrierProperty::EndDrawArrestingWire();

				}
			}
		}
	}
}

void FsRender::DrawVehicle(FsViewPort& viewPort, FsProjection &proj, unsigned int drawFlag)
{
	//Draw Air
	auto& viewPoint = viewPort.viewPoint;
	auto& viewMat = viewPort.viewMat;

	FsAirplane* seeker;
	double airRad;
	YsVec3 airPos;

	seeker = NULL;
	while ((seeker = sim->FindNextAirplane(seeker)) != NULL)
	{
		if (seeker->IsAlive() == YSTRUE)
		{
			airPos = seeker->GetPosition();
			airRad = seeker->GetApproximatedCollideRadius();

			//Skips player airplane when in bombing view
			/*if (viewPort.viewMode == FSBOMBINGVIEW &&
				IsPlayerAirplane(seeker) == YSTRUE &&
				seeker->IsAlive() == YSTRUE)
			{
				continue;
			}*/

			{
				YSBOOL drawCoarseOrdinance;
				drawCoarseOrdinance = cfgPtr->drawCoarseOrdinance;

				double lodDist;

				// If cfgPtr->airLod==0 (Automatic), Weapon LOD is also automatic
				// Otherwise, Weapon LOD depends on drawCoarseOrdinance

				if (camera->IsObjectVisible(sim, seeker, *camera->activeViewPort))
				{
					switch (cfgPtr->airLod)
					{
					case 0: // Default
						lodDist = airRad * 16.0 * viewPort.zoomViewMode; // 20041204
						lodDist *= camera->zoomViewMode; // 2006/08/01
						if ((airPos - viewPoint).GetSquareLength() < lodDist * lodDist)
						{
							seeker->Draw(0, viewPort.viewMat, proj.GetMatrix(), viewPoint, drawFlag, sim->CurrentTime());
						}
						else
						{
							seeker->Draw(1, viewPort.viewMat, proj.GetMatrix(), viewPoint, drawFlag, sim->CurrentTime());
							drawCoarseOrdinance = YSTRUE;
						}
						break;
					case 1: // Always High Quality
						seeker->Draw(0, viewPort.viewMat, proj.GetMatrix(), viewPoint, drawFlag, sim->CurrentTime());
						break;
					case 2: // Always Coarse
						seeker->Draw(1, viewPort.viewMat, proj.GetMatrix(), viewPoint, drawFlag, sim->CurrentTime());
						break;
					case 3: // Super-coarse
						seeker->UntransformedCollisionShell().Draw(
							viewPort.viewMat, proj.GetMatrix(), seeker->GetPosition(), seeker->GetAttitude(), drawFlag);
						break;
					}
					if (cfgPtr->drawOrdinance == YSTRUE)
					{
						seeker->Prop().DrawOrdinanceVisual(
							drawCoarseOrdinance, seeker->weaponShapeOverrideStatic, viewPort.viewMat, proj.GetMatrix(), drawFlag);
					}
				}
			}
		}
	}

	if (sim->GetPlayerObject()->cockpit != nullptr &&
		(viewPort.viewMode == FSCOCKPITVIEW ||
			viewPort.viewMode == FSADDITIONALAIRPLANEVIEW ||
			viewPort.viewMode == FSADDITIONALAIRPLANEVIEW_CABIN))
	{
		sim->GetPlayerObject()->cockpit.Draw(viewPort.viewMat, proj.GetMatrix(), sim->GetPlayerObject()->GetPosition(), sim->GetPlayerObject()->GetAttitude(), drawFlag);
	}
}

void FsRender::DrawEnvironment()
{

}

void FsRender::DrawLightAndShadow()
{
}

void FsRender::DrawSymbologyLayer(FsViewPort& viewPort, FsProjection& proj)
{
	FsSetCameraPosition(viewPort.viewPoint, viewPort.viewAttitude, YSTRUE); // BiStartBuffer(&eye);


	if (cfgPtr->neverDrawAirplaneContainer == YSFALSE)
	{
		if (YSTRUE == sim->NeedToDrawGameInfo(viewPort))
		{
			DrawMarker(viewPort);
			DrawReticles(viewPort, proj);
		}
		else if (cfgPtr->drawPlayerNameAlways == YSTRUE)
		{
			DrawMarker(viewPort);
		}
	}
}

void FsRender::DrawGUI()
{
	DrawFPS();
	DrawGUIDialog();
	DrawTimedMessage();
	DrawDataOverlay(*camera->mainViewPort);
}


//DrawField
void FsRender::DrawField()
{
}

void FsRender::Draw2dMap()
{
}

void FsRender::DrawTerrain()
{
}


//DrawGround, DrawVehicle
void FsRender::DrawExterior(FsViewPort& viewPort)
{
	//Ground
	//auto& viewPoint = viewPort.viewPoint;
	//auto& viewMat = viewPort.viewMat;

	//FsGround* seeker;
	//seeker = NULL;
	//while ((seeker = FindNextGround(seeker)) != NULL)
	//{
	//	if (seeker->IsAlive() == YSTRUE)
	//	{
	//		if (viewPort.viewMode == FSBOMBINGVIEW &&
	//			GetPlayerGround() == seeker)
	//		{
	//			continue;
	//		}

	//		if (camera->IsObjectVisible(this, seeker, *camera->activeViewPort))
	//		{
	//			switch (cfgPtr->gndLod)
	//			{
	//			case 0: // Default
	//				if ((seeker->GetPosition() - viewPoint).GetSquareLength() < (seeker->Prop().GetOutsideRadius() * seeker->Prop().GetOutsideRadius()) * 400.0)
	//				{
	//					seeker->Draw(0, viewMat, proj.GetMatrix(), viewPoint, drawFlag, currentTime);
	//				}
	//				else
	//				{
	//					seeker->Draw(1, viewMat, proj.GetMatrix(), viewPoint, drawFlag, currentTime);
	//				}
	//				break;
	//			case 1: // Always High Quality
	//				seeker->Draw(0, viewMat, proj.GetMatrix(), viewPoint, drawFlag, currentTime);
	//				break;
	//			case 2: // Always Coarse
	//				seeker->Draw(1, viewMat, proj.GetMatrix(), viewPoint, drawFlag, currentTime);
	//				break;
	//			case 3: // Super-coarse
	//				seeker->UntransformedCollisionShell().Draw(
	//					viewMat, proj.GetMatrix(), seeker->GetPosition(), seeker->GetAttitude(), drawFlag);
	//				break;
	//			}
	//		}
	//	}

	//	if ((viewPort.viewMode == FSCOCKPITVIEW ||
	//		viewPort.viewMode == FSADDITIONALAIRPLANEVIEW ||
	//		viewPort.viewMode == FSADDITIONALAIRPLANEVIEW_CABIN) &&
	//		GetPlayerGround() == seeker)
	//	{
	//		if (seeker->cockpit != nullptr)
	//		{
	//			seeker->cockpit.Draw(viewPort.viewMat, proj.GetMatrix(), seeker->GetPosition(), seeker->GetAttitude(), drawFlag);
	//		}
	//	}
	//}

	//double colorScale;
	//if (day == FSDAYLIGHT)
	//{
	//	colorScale = 1.0;
	//}
	//else {
	//	colorScale = 0.1;
	//}
	//FsAircraftCarrierProperty::BeginDrawArrestingWire();
	//for (int i = 0; i < aircraftCarrierList.GetN(); i++)
	//{
	//	if (aircraftCarrierList[i]->IsAlive() == YSTRUE)
	//	{
	//		aircraftCarrierList[i]->Prop().GetAircraftCarrierProperty()->DrawBridge(viewMat);
	//		aircraftCarrierList[i]->Prop().GetAircraftCarrierProperty()->DrawArrestingWire(colorScale);
	//	}
	//}
	//FsAircraftCarrierProperty::EndDrawArrestingWire();

	////Draw Air
	//auto& viewPoint = viewPort.viewPoint;
	//auto& viewMat = viewPort.viewMat;

	//FsAirplane* seeker;
	//double airRad;
	//YsVec3 airPos;

	//seeker = NULL;
	//while ((seeker = FindNextAirplane(seeker)) != NULL)
	//{
	//	if (seeker->IsAlive() == YSTRUE)
	//	{
	//		airPos = seeker->GetPosition();
	//		airRad = seeker->GetApproximatedCollideRadius();

	//		if (viewPort.viewMode == FSBOMBINGVIEW &&
	//			IsPlayerAirplane(seeker) == YSTRUE &&
	//			seeker->IsAlive() == YSTRUE)
	//		{
	//			continue;
	//		}

	//		{
	//			YSBOOL drawCoarseOrdinance;
	//			drawCoarseOrdinance = cfgPtr->drawCoarseOrdinance;

	//			double lodDist;

	//			// If cfgPtr->airLod==0 (Automatic), Weapon LOD is also automatic
	//			// Otherwise, Weapon LOD depends on drawCoarseOrdinance

	//			if (camera->IsObjectVisible(this, seeker, *camera->activeViewPort))
	//			{
	//				switch (cfgPtr->airLod)
	//				{
	//				case 0: // Default
	//					lodDist = airRad * 16.0 * viewPort.zoomViewMode; // 20041204
	//					lodDist *= camera->zoomViewMode; // 2006/08/01
	//					if ((airPos - viewPoint).GetSquareLength() < lodDist * lodDist)
	//					{
	//						seeker->Draw(0, viewPort.viewMat, proj.GetMatrix(), viewPoint, drawFlag, currentTime);
	//					}
	//					else
	//					{
	//						seeker->Draw(1, viewPort.viewMat, proj.GetMatrix(), viewPoint, drawFlag, currentTime);
	//						drawCoarseOrdinance = YSTRUE;
	//					}
	//					break;
	//				case 1: // Always High Quality
	//					seeker->Draw(0, viewPort.viewMat, proj.GetMatrix(), viewPoint, drawFlag, currentTime);
	//					break;
	//				case 2: // Always Coarse
	//					seeker->Draw(1, viewPort.viewMat, proj.GetMatrix(), viewPoint, drawFlag, currentTime);
	//					break;
	//				case 3: // Super-coarse
	//					seeker->UntransformedCollisionShell().Draw(
	//						viewPort.viewMat, proj.GetMatrix(), seeker->GetPosition(), seeker->GetAttitude(), drawFlag);
	//					break;
	//				}
	//				if (cfgPtr->drawOrdinance == YSTRUE)
	//				{
	//					seeker->Prop().DrawOrdinanceVisual(
	//						drawCoarseOrdinance, seeker->weaponShapeOverrideStatic, viewPort.viewMat, proj.GetMatrix(), drawFlag);
	//				}
	//			}
	//		}
	//	}

	//	if ((viewPort.viewMode == FSCOCKPITVIEW ||
	//		viewPort.viewMode == FSADDITIONALAIRPLANEVIEW ||
	//		viewPort.viewMode == FSADDITIONALAIRPLANEVIEW_CABIN) &&
	//		IsPlayerAirplane(seeker) == YSTRUE && seeker->IsAlive() == YSTRUE)
	//	{
	//		if (seeker->cockpit != nullptr)
	//		{
	//			seeker->cockpit.Draw(viewPort.viewMat, proj.GetMatrix(), seeker->GetPosition(), seeker->GetAttitude(), drawFlag);
	//		}
	//		else if (cockpit != nullptr)
	//		{
	//			cockpit->Draw(viewPort.viewMat, proj.GetMatrix(), seeker->GetPosition(), seeker->GetAttitude(), drawFlag);
	//		}
	//	}
	//}


	// Smoke and vapor must be drawn later due to trasnparency.
	// Hence, now they are drawn in SimDrawAirplaneVaporSmoke
}

void FsRender::DrawInterior(FsViewPort& viewPort, FsProjection proj)
{
	int instDrawSwitch = sim->GetInstrumentDrawSwitch(viewPort);
	//FSISS_NOINSTRUMENT=0,
	//FSISS_2DHUD = 1,
	//FSISS_2DINSTPANEL_NOT_USED_ANY_MORE = 2,
	//FSISS_3DHUD = 4,
	//FSISS_3DINSTPANEL = 8

	FsExistence* obj;
	obj = sim->GetPlayerObject();
	if (obj != nullptr)
	{
		//Cockpit mesh
		/*if (sim->GetPlayerObject()->cockpit != nullptr &&
			(viewPort.viewMode == FSCOCKPITVIEW ||
				viewPort.viewMode == FSADDITIONALAIRPLANEVIEW ||
				viewPort.viewMode == FSADDITIONALAIRPLANEVIEW_CABIN))
		{
			obj->cockpit.Draw(viewPort.viewMat, proj.GetMatrix(), obj->GetPosition(), obj->GetAttitude(), drawFlag);
		}*/

		YsVec3 localViewPos;
		YsVec3 offset;
		YsMatrix4x4 instViewMat;
		YsAtt3 instViewAtt;

		offset = obj->GetPosition();

		int searchId;
		if (viewPort.currentViewId < viewPort.parentObject->CommonProp().GetNumOnboardViewpoint())
		{
			searchId = viewPort.currentViewId;
		}
		else
		{
			searchId = 0;
		}
		const FsOnboardViewpoint* onboard;
		onboard = obj->CommonProp().GetOnboardViewpoint(searchId);
		localViewPos = onboard->pos;
		YsVec3 fakeViewPos = localViewPos;
		obj->GetAttitude().Mul(fakeViewPos, fakeViewPos);
		/////////////

		if (YSTRUE == sim->NeedToDrawInstrument(viewPort))
		{
			// This block draws 3D HUD and 3D Inst Panel
			if (0 != (instDrawSwitch & (4 | 8)))
			{
				instViewAtt = viewPort.viewAttitude;

				instViewMat.Initialize();
				instViewMat.RotateXY(-instViewAtt.b());
				instViewMat.RotateZY(-instViewAtt.p());
				instViewMat.RotateXZ(-instViewAtt.h());
				instViewMat.Translate(-fakeViewPos);

				FsSetCameraPosition(fakeViewPos, instViewAtt, YSFALSE); // BiStartBuffer(&eye);
			}
			if (0 != (instDrawSwitch & 8))
			{
				DrawInst(fakeViewPos, localViewPos);
			}
			if (0 != (instDrawSwitch & 4))
			{
				DrawHud(viewPort, fakeViewPos, instViewAtt);
			}

			if (0 != (instDrawSwitch & 1))
			{
				instViewAtt = obj->GetAttitude();

				instViewMat.Initialize();
				instViewMat.RotateXY(-instViewAtt.b());
				instViewMat.RotateZY(-instViewAtt.p());
				instViewMat.RotateXZ(-instViewAtt.h());
				instViewMat.Translate(-fakeViewPos);

				FsSetCameraPosition(fakeViewPos, instViewAtt, YSFALSE); // BiStartBuffer(&eye);

				// Attitude Indicator (2D HUD)
				YsAtt3 indicatedAttitude(
					cockpitIndicationSet.inst.heading,
					cockpitIndicationSet.inst.pitch,
					cockpitIndicationSet.inst.bank);
				hud->DrawAttitude(fakeViewPos, indicatedAttitude, fakeViewPos, instViewAtt);
			}

			if (0 != (instDrawSwitch & (4 | 1)) && obj->IsAirplane() == YSTRUE)
			{
				// Velocity Vector Marker
				FsAirplane* air = (FsAirplane*)obj;
				if (air->Prop().GetVectorMarker() == YSTRUE)
				{
					YsVec3 vel;
					air->Prop().GetVelocity(vel);
					hud->DrawVelocityVectorIndicator(fakeViewPos, instViewAtt, vel);
				}
			}
		}
	}
	
	//Aircraft
	//if ((viewPort.viewMode == FSCOCKPITVIEW ||
	//	viewPort.viewMode == FSADDITIONALAIRPLANEVIEW ||
	//	viewPort.viewMode == FSADDITIONALAIRPLANEVIEW_CABIN) &&
	//	IsPlayerAirplane(seeker) == YSTRUE && seeker->IsAlive() == YSTRUE)
	//{
	//	if (seeker->cockpit != nullptr)
	//	{
	//		seeker->cockpit.Draw(viewPort.viewMat, proj.GetMatrix(), seeker->GetPosition(), seeker->GetAttitude(), drawFlag);
	//	}
	//	else if (cockpit != nullptr)
	//	{
	//		cockpit->Draw(viewPort.viewMat, proj.GetMatrix(), seeker->GetPosition(), seeker->GetAttitude(), drawFlag);
	//	}
	//}

	////ground
	//if ((viewPort.viewMode == FSCOCKPITVIEW ||
	//	viewPort.viewMode == FSADDITIONALAIRPLANEVIEW ||
	//	viewPort.viewMode == FSADDITIONALAIRPLANEVIEW_CABIN) &&
	//	GetPlayerGround() == seeker)
	//{
	//	if (seeker->cockpit != nullptr)
	//	{
	//		seeker->cockpit.Draw(viewPort.viewMat, proj.GetMatrix(), seeker->GetPosition(), seeker->GetAttitude(), drawFlag);
	//	}
	//}

	//Instruments/HUD
	//Ground
	//YsVec3 localViewPos;
	//YsVec3 offset;
	//YsMatrix4x4 instViewMat;
	//YsAtt3 instViewAtt;

	//offset = gnd->GetPosition();

	//switch (viewPort.viewMode)
	//{
	//default:
	//case FSCOCKPITVIEW:
	//	localViewPos = gnd->Prop().GetUserViewPoint();
	//	break;
	//case FSADDITIONALAIRPLANEVIEW:
	//case FSADDITIONALAIRPLANEVIEW_CABIN:
	//	const FsAdditionalViewpoint* vp;
	//	vp = gnd->Prop().GetAdditionalView(viewPort.currentViewId);
	//	if (vp != NULL)
	//	{
	//		localViewPos = vp->pos;
	//	}
	//	break;
	//}
	//YsVec3 fakeViewPos = localViewPos;
	//gnd->GetAttitude().Mul(fakeViewPos, fakeViewPos);


	//instViewAtt = viewPort.viewAttitude;

	//instViewMat.Initialize();
	//instViewMat.RotateXY(-instViewAtt.b());
	//instViewMat.RotateZY(-instViewAtt.p());
	//instViewMat.RotateXZ(-instViewAtt.h());
	//instViewMat.Translate(-fakeViewPos);

	//FsSetCameraPosition(fakeViewPos, instViewAtt, YSFALSE); // BiStartBuffer(&eye);

	//if (YSTRUE == NeedToDrawInstrument(viewPort))
	//{
	//	SimDrawHud3d(fakeViewPos, instViewAtt, cockpitIndicationSet);
	//}


	//FsFlushScene(); // BiFlushBuffer();
	////FsSetCameraPosition(viewPort.viewPoint, viewPort.viewAttitude, YSTRUE); // BiStartBuffer(&eye);


	///*if (cfgPtr->neverDrawAirplaneContainer == YSFALSE)
	//{
	//	if (YSTRUE == NeedToDrawGameInfo(viewPort))
	//	{
	//		SimDrawContainer(viewPort);
	//		SimDrawGunAim();
	//		SimDrawBombingAim(viewPort);
	//	}
	//	else if (cfgPtr->drawPlayerNameAlways == YSTRUE)
	//	{
	//		SimDrawContainer(viewPort);
	//	}
	//}*/


	//FsFlushScene(); // BiFlushBuffer();

	////Airplane
	//YsVec3 localViewPos;
	//YsVec3 offset;
	//YsMatrix4x4 instViewMat;
	//YsAtt3 instViewAtt;

	//offset = air->GetPosition();

	//int searchId;
	//if (viewPort.currentViewId < viewPort.parentObject->CommonProp().GetNumOnboardViewpoint())
	//{
	//	searchId = viewPort.currentViewId;
	//}
	//else
	//{
	//	searchId = 0;
	//}
	//const FsOnboardViewpoint* onboard;
	//onboard = air->CommonProp().GetOnboardViewpoint(searchId);
	//localViewPos = onboard->pos;
	//YsVec3 fakeViewPos = localViewPos;
	//air->GetAttitude().Mul(fakeViewPos, fakeViewPos);

	//if (YSTRUE == NeedToDrawInstrument(viewPort))
	//{
	//	// This block draws 3D HUD and 3D Inst Panel
	//	if (0 != (instDrawSwitch & (FSISS_3DHUD | FSISS_3DINSTPANEL)))
	//	{
	//		instViewAtt = viewPort.viewAttitude;

	//		instViewMat.Initialize();
	//		instViewMat.RotateXY(-instViewAtt.b());
	//		instViewMat.RotateZY(-instViewAtt.p());
	//		instViewMat.RotateXZ(-instViewAtt.h());
	//		instViewMat.Translate(-fakeViewPos);

	//		FsSetCameraPosition(fakeViewPos, instViewAtt, YSFALSE); // BiStartBuffer(&eye);
	//	}
	//	if (0 != (instDrawSwitch & FSISS_3DINSTPANEL))
	//	{
	//		SimDrawInstPanel3d(fakeViewPos, localViewPos, cockpitIndicationSet);
	//	}
	//	if (0 != (instDrawSwitch & FSISS_3DHUD))
	//	{
	//		SimDrawHud3d(fakeViewPos, instViewAtt, cockpitIndicationSet);
	//	}

	//	if (0 != (instDrawSwitch & FSISS_2DHUD))
	//	{
	//		instViewAtt = air->GetAttitude();

	//		instViewMat.Initialize();
	//		instViewMat.RotateXY(-instViewAtt.b());
	//		instViewMat.RotateZY(-instViewAtt.p());
	//		instViewMat.RotateXZ(-instViewAtt.h());
	//		instViewMat.Translate(-fakeViewPos);

	//		FsSetCameraPosition(fakeViewPos, instViewAtt, YSFALSE); // BiStartBuffer(&eye);

	//		// Attitude Indicator (2D HUD)
	//		YsAtt3 indicatedAttitude(
	//			cockpitIndicationSet->inst.heading,
	//			cockpitIndicationSet->inst.pitch,
	//			cockpitIndicationSet->inst.bank);
	//		hud->DrawAttitude(fakeViewPos, indicatedAttitude, fakeViewPos, instViewAtt);
	//	}

	//	if (0 != (instDrawSwitch & (FSISS_3DHUD | FSISS_2DHUD)))
	//	{
	//		// Velocity Vector Marker
	//		if (air->Prop().GetVectorMarker() == YSTRUE)
	//		{
	//			YsVec3 vel;
	//			air->Prop().GetVelocity(vel);
	//			hud->DrawVelocityVectorIndicator(fakeViewPos, instViewAtt, vel);
	//		}
	//	}
	//}

	// // Prepare to draw attitude on HUD
	// printf("2\n");FsTestPerformance();
	FsFlushScene(); // BiFlushBuffer();
}

//DrawWeather, DrawLightAndShadow
void FsRender::DrawClouds(FsViewPort& viewPort, FsProjection& proj)
{
	weather->DrawCloudLayer(viewPort.viewPoint);  // DrawCloudLayer must come before drawing solid clouds, which may be drawn by particles

	if (cfgPtr->cloudType == FSCLOUDSOLID)
	{
		cloud3d->Draw(day, *weather, viewPort.viewMat, proj.nearz, proj.farz, proj.tanFov);
	}

	if (cfgPtr->cloudType == FSCLOUDFLAT && day != FSNIGHT)
	{
		cloud2d->Draw();
	}
}

void FsRender::DrawFog()
{
}

void FsRender::CalculateShadow(FsViewPort& viewPort)
{

	if (YSTRUE == FsIsShadowMapAvailable())
	{
		FsProjection prj = *viewPort.projection;
		YsAtt3 lightViewAtt;

		const auto cameraEv = viewPort.viewAttitude.GetForwardVector();
		const auto cameraUv = viewPort.viewAttitude.GetUpVector();

		const YsVec3 lightEv = -YsUnitVector(cfgPtr->lightSourceDirection);
		const double cameraEvSimilarity = fabs(lightEv * cameraEv);
		const double cameraUvSimilarity = fabs(lightEv * cameraUv);
		const YsVec3 lightUv = (cameraEvSimilarity < cameraUvSimilarity ? cameraEv : cameraUv);

		lightViewAtt.SetTwoVector(lightEv, lightUv);


		//		// Cascade Shadow Map
		//		auto projMat=prj.GetMatrix();
		//		YsPlane pln[6];
		//		YsCalcualteViewFrustumPlaneFromProjectionMatrix(pln,projMat);
		//		YsVec3 v[4]=
		//		{
		//			pln[0].GetNormal()^pln[2].GetNormal(),
		//			pln[2].GetNormal()^pln[1].GetNormal(),
		//			pln[1].GetNormal()^pln[3].GetNormal(),
		//			pln[3].GetNormal()^pln[0].GetNormal(),
		//		};
		//		double nearZ=pln[4].GetOrigin().z();
		//		double farZ=pln[5].GetOrigin().z();
		//		// v[] vectors of four corners of the view frustum.
		//		// nearZ, farZ positive clipping plane distance.
		//
		//		auto vz=v[0].z();
		//		for(auto &x : v)
		//		{
		//			viewPort.viewMat.MulInverse(x,x,0.0);
		//		}
		//
		//		YsArray <double,8> zProfile;
		//		zProfile.Add(10.0);
		//		zProfile.Add(100.0);
		//		zProfile.Add(500.0);
		//		zProfile.Add(8000.0);  // Must be max_num_shadowmap+1 dists.
		//
		//		auto &commonTexture=FsCommonTexture::GetCommonTexture();
		//		assert(commonTexture.GetMaxNumShadowMap()==viewPort::NUM_SHADOW_MAP);
		//		assert(commonTexture.GetMaxNumShadowMap()==zProfile.GetN()-1);
		//
		//		for(YSSIZE_T i=0; i<zProfile.GetN()-1; ++i)
		//		{
		//			double t0=zProfile[i]  /vz;
		//			double t1=zProfile[i+1]/vz;
		//
		//			YsVec3 frustumCorner[8]=
		//			{
		//				viewPort.viewPoint+v[0]*t0,
		//				viewPort.viewPoint+v[1]*t0,
		//				viewPort.viewPoint+v[2]*t0,
		//				viewPort.viewPoint+v[3]*t0,
		//				viewPort.viewPoint+v[0]*t1,
		//				viewPort.viewPoint+v[1]*t1,
		//				viewPort.viewPoint+v[2]*t1,
		//				viewPort.viewPoint+v[3]*t1,
		//			};
		//			YsBoundingBoxMaker3 bbx;
		//			for(auto &fc : frustumCorner)
		//			{
		//				lightViewAtt.MulInverse(fc,fc);
		//				bbx.Add(fc);
		//			}
		//
		//			const double dx=bbx[1].x()-bbx[0].x();
		//			const double dy=bbx[1].y()-bbx[0].y();
		//			const double dz=bbx[1].z()-bbx[0].z();
		//			const double aspect=dx/dy;
		//printf("%d %lf %lf %lf\n",i,dx,dy,dz);
		//			auto nearCen=bbx.GetCenter();
		//			nearCen.SetZ(bbx[0].z());
		//
		//			lightViewAtt.Mul(nearCen,nearCen);
		//			const YsVec3 lightOrigin=nearCen;
		//
		//			auto &m=viewPort.shadowViewMat[i];
		//			m.LoadIdentity();
		//			m.RotateXY(-lightViewAtt.b());
		//			m.RotateZY(-lightViewAtt.p());
		//			m.RotateXZ(-lightViewAtt.h());
		//			m.Translate(-lightOrigin);
		//
		//			YsProjectionTransformation proj;
		//			proj.SetProjectionMode(YsProjectionTransformation::ORTHOGONAL);
		//			proj.SetAspectRatio(aspect);
		//			proj.SetOrthogonalProjectionHeight(dy);
		//			proj.SetNearFar(0.0,dz);
		//			viewPort.shadowProjMat[i]=proj.GetProjectionMatrix();
		//		}


				// Control distance based on sin(theata)
				// where theata is the angle between the lightVec and cameraVec
		{
			const auto cameraEv = viewPort.viewAttitude.GetForwardVector();
			const YsVec3 lightEv = -YsUnitVector(cfgPtr->lightSourceDirection);
			const double cosTheata = cameraEv * lightEv;
			const double sinTheata = sqrt(1.0 - YsSmaller(1.0, cosTheata * cosTheata));

			const double baseDist = YsBound(viewPort.offsetRadius, 30.0, 200.0);

			const double lightVolumeProfile[3] =
			{
				baseDist,
				1500.0,
				12000.0
			};
			const double lightDepthProfile[3] =
			{
				lightVolumeProfile[0] * 30.0,
				lightVolumeProfile[1] * 3.5,
				lightVolumeProfile[2] * 0.6
			};
			const double lightPullProfile[3] =
			{
				lightDepthProfile[0] / 3.0,
				lightDepthProfile[1] / 3.0,
				lightDepthProfile[2] / 3.0
			};
			for (int i = 0; i < 3; ++i)
			{
				const YsVec3 push = cameraEv * lightVolumeProfile[i] * sinTheata;
				const YsVec3 lightOrigin = viewPort.viewPoint + push - lightEv * lightPullProfile[i];

				viewPort.shadowViewMat[i].LoadIdentity();
				viewPort.shadowViewMat[i].RotateXY(-lightViewAtt.b());
				viewPort.shadowViewMat[i].RotateZY(-lightViewAtt.p());
				viewPort.shadowViewMat[i].RotateXZ(-lightViewAtt.h());
				viewPort.shadowViewMat[i].Translate(-lightOrigin);

				// Needs adjustment, and should use cascade-shadow map. -> Nah, forget about it.  Cascade shadow map doesn't work.
				YsProjectionTransformation proj;
				proj.SetProjectionMode(YsProjectionTransformation::ORTHOGONAL);
				proj.SetAspectRatio(1.0);
				proj.SetOrthogonalProjectionHeight(lightVolumeProfile[i] * 2.0);
				proj.SetNearFar(0.0, lightDepthProfile[i]);
				viewPort.shadowProjMat[i] = proj.GetProjectionMatrix();
			}
		}


		// Ad-hoc shadow transformation
//		{
//			const YsVec3 lightOrigin=viewPort.viewPoint-lightEv*200.0;
//		
//			for(auto &m : viewPort.shadowViewMat)
//			{
//				m.LoadIdentity();
//				m.RotateXY(-lightViewAtt.b());
//				m.RotateZY(-lightViewAtt.p());
//				m.RotateXZ(-lightViewAtt.h());
//				m.Translate(-lightOrigin);
//			}
//		
//			// Needs adjustment, and should use cascade-shadow map.
//			YsProjectionTransformation proj;
//			proj.SetProjectionMode(YsProjectionTransformation::ORTHOGONAL);
//			proj.SetAspectRatio(1.0);
//			proj.SetOrthogonalProjectionHeight(150.0);
//			proj.SetNearFar(0.0,1000.0);
//			viewPort.shadowProjMat[0]=proj.GetProjectionMatrix();
//		
//			proj.SetOrthogonalProjectionHeight(2000.0);
//			proj.SetNearFar(0.0,5000.0);
//			viewPort.shadowProjMat[1]=proj.GetProjectionMatrix();
//
//			proj.SetOrthogonalProjectionHeight(5000.0);
//			proj.SetNearFar(0.0,10000.0);
//			viewPort.shadowProjMat[2]=proj.GetProjectionMatrix();
//		}
	}
	else
	{
		for (auto& m : viewPort.shadowProjMat)
		{
			m.LoadIdentity();
		}
		for (auto& m : viewPort.shadowViewMat)
		{
			m.LoadIdentity();
		}
	}
}

void FsRender::DrawShadow(FsViewPort& viewPort, FsProjection& proj)
{
	//draw shadowmap
	if (YSTRUE == FsIsShadowMapAvailable() && cfgPtr->drawShadow == YSTRUE)
	{
		auto& viewPoint = viewPort.viewPoint;
		FsProjection* proj = viewPort.projection;

		auto& commonTexture = FsCommonTexture::GetCommonTexture();
		commonTexture.ReadyShadowMap();

		for (int i = 0; i < commonTexture.GetMaxNumShadowMap(); ++i)
		{
			auto texUnit = commonTexture.GetShadowMapTexture(i);
			if (nullptr != texUnit)
			{
				auto& projMat = viewPort.shadowProjMat[i];
				auto& viewMat = viewPort.shadowViewMat[i];
				auto texWid = texUnit->GetWidth();
				auto texHei = texUnit->GetHeight();

				texUnit->BindFrameBuffer();

				FsBeginRenderShadowMap(projMat, viewMat, texWid, texHei);

				field->DrawVisual(viewMat, projMat, YSTRUE, cfgPtr->useOpenGlGroundTexture); // forShadowMap=YSTRUE

				FsAirplane* airSeeker;
				airSeeker = NULL;
				while ((airSeeker = sim->FindNextAirplane(airSeeker)) != NULL)
				{
					if (airSeeker->isSubpixel == YSFALSE && (cfgPtr->shadowOfDeadAirplane == YSTRUE || airSeeker->IsAlive() == YSTRUE))
					{
						airSeeker->DrawShadow(viewMat, projMat, YsIdentity4x4());
						if (cfgPtr->drawOrdinance == YSTRUE)
						{
							airSeeker->Prop().DrawOrdinanceVisual(
								cfgPtr->drawCoarseOrdinance, airSeeker->weaponShapeOverrideStatic, viewMat, projMat, YsVisual::DRAWALL);
						}
					}
				}

				FsGround* gndSeeker;
				gndSeeker = NULL;
				while ((gndSeeker = sim->FindNextGround(gndSeeker)) != NULL)
				{
					if (gndSeeker->isSubpixel == YSFALSE && gndSeeker->Prop().NoShadow() != YSTRUE && (cfgPtr->shadowOfDeadAirplane == YSTRUE || gndSeeker->IsAlive() == YSTRUE))
					{
						gndSeeker->DrawShadow(viewMat, projMat, YsIdentity4x4());
					}
				}
				FsEndRenderShadowMap();

				texUnit->Bind(5 + i);
				FsEnableShadowMap(viewPort.viewMat, projMat, viewMat, 5 + i, 0 + i);
			}
		}
	}
	else
	{
		auto& commonTexture = FsCommonTexture::GetCommonTexture();
		for (int i = 0; i < commonTexture.GetMaxNumShadowMap(); ++i)
		{
			FsDisableShadowMap(5 + i, 0 + i);
		}
	}

	//VertexShadow
	if (YSTRUE != FsIsShadowMapAvailable() || cfgPtr->drawShadow != YSTRUE)
	{
		FsBeginDrawShadow();  // Set polygon offset -1,-1 and enable.
	
		//drawcomplexshadow
		auto& viewPoint = viewPort.viewPoint;
		auto& viewMat = viewPort.viewMat;
		auto& projMat = proj.GetMatrix();

		if (cfgPtr->drawShadow == YSTRUE)
		{
			FsAirplane* airSeeker;
			YsVec3 pos;
			airSeeker = NULL;
			while ((airSeeker = sim->FindNextAirplane(airSeeker)) != NULL)
			{
				if (cfgPtr->shadowOfDeadAirplane != YSTRUE && airSeeker->IsAlive() != YSTRUE)
				{
					continue;
				}

				pos = airSeeker->GetPosition();

				// Shadow on deck >>
				/*int i;
				for (i = 0; i < aircraftCarrierList.GetN(); i++)
				{
					FsAircraftCarrierProperty* prop;
					double deckHeight;
					YsVec3 deckNom;

					prop = aircraftCarrierList[i]->Prop().GetAircraftCarrierProperty();
					deckHeight = prop->GetDeckHeightAndNormal(deckNom, pos);

					if (aircraftCarrierList[i]->IsAlive() == YSTRUE &&
						viewPoint.y() >= deckHeight &&
						pos.y() >= deckHeight &&
						prop->IsOnDeck(pos) == YSTRUE)
					{
						const YsVec3 terOrg(pos.x(), deckHeight + 0.01, pos.z());
						const YsVec3& terNom = YsYVec();
						const YsVec3& lightDir = -YsYVec();
						YsMatrix4x4 shadowTfm;
						if (YSOK == YsMakePlaneProjectionMatrix(shadowTfm, terOrg, terNom, lightDir))
						{
							if ((viewPoint - terOrg).GetSquareLength() < 100.0 * 100.0)
							{
								airSeeker->DrawShadow(viewMat, projMat, shadowTfm);
							}
							else
							{
								airSeeker->DrawApproximatedShadow(viewMat, projMat, shadowTfm);
							}
						}
					}
				}*/
				// Shadow on deck <<

				YsVec3 terOrg = airSeeker->terrainOrg;
				const YsVec3& terNom = airSeeker->terrainNom;
				const YsVec3& lightDir = -YsYVec();
				terOrg.AddY(0.01);
				YsMatrix4x4 shadowTfm;
				if (YSOK == YsMakePlaneProjectionMatrix(shadowTfm, terOrg, terNom, lightDir))
				{
					if (airSeeker->IsAlive() == YSTRUE && (viewPoint - terOrg).GetSquareLength() < 100.0 * 100.0)
					{
						airSeeker->DrawShadow(viewMat, projMat, shadowTfm);
					}
					else
					{
						airSeeker->DrawApproximatedShadow(viewMat, projMat, shadowTfm);
					}
				}
			}

			FsGround* gndSeeker;
			FsProjection prj = *viewPort.projection;

			gndSeeker = NULL;
			while ((gndSeeker = sim->FindNextGround(gndSeeker)) != NULL)
			{
				if (cfgPtr->shadowOfDeadAirplane != YSTRUE && gndSeeker->IsAlive() != YSTRUE)
				{
					continue;
				}
				if (gndSeeker->Prop().NoShadow() == YSTRUE || YSTRUE == gndSeeker->PiggyBack())
				{
					continue;
				}

				pos = gndSeeker->GetPosition();
				pos.SetY(gndSeeker->elevation);

				YsVec3 terOrg = gndSeeker->terrainOrg;
				const YsVec3& terNom = gndSeeker->terrainNom;
				const YsVec3& lightDir = -YsYVec();
				terOrg.AddY(0.01);
				YsMatrix4x4 shadowTfm;
				if (YSOK == YsMakePlaneProjectionMatrix(shadowTfm, terOrg, terNom, lightDir))
				{
					if (gndSeeker->IsAlive() == YSTRUE && (viewPoint - pos).GetSquareLength() < 100.0 * 100.0)
					{
						gndSeeker->DrawShadow(viewMat, projMat, shadowTfm);
					}
					else
					{
						double objRad, distance, apparentRad;

						objRad = gndSeeker->Prop().GetOutsideRadius();
						distance = (gndSeeker->GetPosition() - viewPoint).GetLength();
						apparentRad = objRad * prj.prjPlnDist / distance;

						if (apparentRad >= 1)  // Apparent Radius is larger than 1 pixels
						{
							gndSeeker->DrawApproximatedShadow(viewMat, projMat, shadowTfm);
						}
					}
				}
			}
		}
		else
		{
			FsAirplane* airSeeker;
			airSeeker = NULL;
			while ((airSeeker = sim->FindNextAirplane(airSeeker)) != NULL)
			{
				// 2001/11/22
				if (cfgPtr->shadowOfDeadAirplane != YSTRUE && airSeeker->IsAlive() != YSTRUE)
				{
					continue;
				}

				YsVec3 terOrg = airSeeker->terrainOrg;
				const YsVec3& terNom = airSeeker->terrainNom;
				const YsVec3& lightDir = -YsYVec();
				terOrg.AddY(0.01);
				YsMatrix4x4 shadowTfm;
				if (YSOK == YsMakePlaneProjectionMatrix(shadowTfm, terOrg, terNom, lightDir))
				{
					airSeeker->DrawApproximatedShadow(viewMat, projMat, shadowTfm);
				}
			}
		}
		FsEndDrawShadow();    // Disable polygon offset.
	}
}

void FsRender::DrawParticles(FsViewPort& viewPort, FsProjection& prj)
{
	if (cfgPtr->cloudType == FSCLOUDPARTICLE)
	{
		cloud3d->AddToParticleManager(partMan, day, *weather, viewPort.viewAttitude.GetForwardVector(), viewPort.viewMat, prj.nearz, prj.farz, prj.tanFov);
	}
	if (cfgPtr->smkType == FSSMKPARTICLE)
	{
		bulletHolder->AddToParticleManager(partMan, sim->CurrentTime());
		for (FsAirplane* seeker = nullptr; nullptr != (seeker = sim->FindNextAirplane(seeker)); )
		{
			seeker->AddSmokeToParticleManager(partMan, sim->CurrentTime(), cfgPtr->smkRemainTime, sim);
		}
	}
		
	partMan.Sort(viewPort.viewPoint, viewPort.viewAttitude.GetForwardVector(), threadPool);
		
	auto& commonTexture = FsCommonTexture::GetCommonTexture();
	commonTexture.GetParticleSpriteTexture();
		
	if (YSTRUE == FsIsPointSpriteAvailable())
	{
		const double pointSpriteDistThreshold = 1000.0;
		partMan.MakeBufferForTriangle(viewPort.viewAttitude.GetForwardVector(), 0.125, pointSpriteDistThreshold);
		partMan.MakeBufferForPointSprite(pointSpriteDistThreshold);
	}
	else
	{
		partMan.MakeBufferForTriangle(viewPort.viewAttitude.GetForwardVector(), 0.125, prj.farz);
	}


	particleStore->Draw(partMan);  // Draw before explosion.  Burning fire must not be hidden by semi-transparent smoke sphere.

}

void FsRender::DrawExplosion(FsViewPort& viewPort)
{
	explosionHolder->Draw(viewPort.viewPoint, cfgPtr->drawTransparency, cfgPtr->useOpenGlListForExplosion);
}

void FsRender::DrawSmoke()
{
	FsAirplane* seeker;
	seeker = NULL;

	while ((seeker = sim->FindNextAirplane(seeker)) != NULL)
	{
		if (cfgPtr->smkType != FSSMKPARTICLE)
		{
			seeker->DrawSmoke(sim->CurrentTime(), cfgPtr->smkRemainTime, cfgPtr->smkType, cfgPtr->smkStep, cfgPtr->drawTransparentSmoke);
		}
	}
}

void FsRender::DrawVapour()
{
	FsAirplane* seeker;
	seeker = NULL;
	while ((seeker = sim->FindNextAirplane(seeker)) != NULL)
	{
		if (seeker->IsAlive() == YSTRUE)
		{
			seeker->DrawVapor(sim->CurrentTime(), 0.5, 4, cfgPtr->drawTransparentVapor, colorScale);
		}
	}
}


//DrawSymbologyLayer
YSBOOL FsRender::CheckDrawInstrument(FsViewPort& viewPort)
{
	//check inst switch
	instDrawSwitch = 0;
	const FsOnboardViewpoint* onboard;
	const FsAirplane* playerPlane = sim->GetPlayerAirplane();
	if (viewPort.parentObject != NULL)
	{
		int searchId;
		if (viewPort.currentViewId < viewPort.parentObject->CommonProp().GetNumOnboardViewpoint())
		{
			searchId = viewPort.currentViewId;
		}
		else
		{
			searchId = 0;
		}
		onboard = viewPort.parentObject->CommonProp().GetOnboardViewpoint(searchId);
		if (onboard->hasInstrument == YSTRUE && ((FsAirplane*)viewPort.parentObject)->instPanel != NULL)
		{
			instDrawSwitch += 8;
		}
		if (onboard->hasHUD == YSTRUE || (cfgPtr->useHudAlways == YSTRUE && onboard->isInterior == YSTRUE)) //This might break F8 HUD setting?
		{
			if (YSTRUE != cfgPtr->useSimpleHud)
			{
				instDrawSwitch += 4;
			}
			else
			{
				instDrawSwitch += 1;
			}
		}
	}

	//needdrawinst
	if (playerPlane != NULL && playerPlane->IsAlive() == YSTRUE)
	{
		unsigned int instDrawSwitch = sim->GetInstrumentDrawSwitch(viewPort);
		const double angleThr = YsDegToRad(10.0);

		if (viewPort.viewMode == FSCOCKPITVIEW || viewPort.viewMode == FSADDITIONALAIRPLANEVIEW)
		{
			if (0 != (instDrawSwitch & (4 | 8)))
			{
				return YSTRUE;
			}
			else if (fabs(viewPort.viewHdg) < angleThr && fabs(viewPort.viewPch) < angleThr)
			{
				return YSTRUE;
			}

		}
		if (cfgPtr->showHudAlways == YSTRUE)
		{
			if (viewPort.viewMode == FSCOCKPITVIEW ||
				viewPort.viewMode == FSADDITIONALAIRPLANEVIEW ||
				viewPort.viewMode == FSOUTSIDEPLAYERPLANE ||
				viewPort.viewMode == FSFIXEDPOINTPLAYERPLANE ||
				viewPort.viewMode == FSVARIABLEPOINTPLAYERPLANE ||
				viewPort.viewMode == FSFROMTOPOFPLAYERPLANE ||
				viewPort.viewMode == FSPLAYERPLANEFROMSIDE ||
				viewPort.viewMode == FSOUTSIDEPLAYER2 ||
				viewPort.viewMode == FSOUTSIDEPLAYER3)
			{
				return YSTRUE;
			}
		}
	}

	const FsGround* playerGround = sim->GetPlayerGround();
	if (NULL != playerGround && YSTRUE == playerGround->IsAlive())
	{
		if (FSCOCKPITVIEW == viewPort.viewMode /* && FSWEAPON_NULL!=playerGround->Prop().GetWeaponOfChoice() */)
		{
			return YSTRUE;
		}
	}

	return YSFALSE;
}

YSBOOL FsRender::CheckDrawHUD(FsViewPort& viewPort)
{
	const FsExistence* playerObj = sim->GetPlayerObject();
	if (playerObj != NULL && playerObj->IsAlive() == YSTRUE)
	{
		if (FSBOMBINGVIEW == viewPort.viewMode)
		{
			return YSTRUE;
		}

		if (FSCOCKPITVIEW == viewPort.viewMode && FSEX_GROUND == playerObj->GetType())
		{
			return YSTRUE;
		}

		unsigned int instDrawSwitch = sim->GetInstrumentDrawSwitch(viewPort);
		const double angleThr = (0 != (instDrawSwitch & (1 | 4 | 8)) ? YsDegToRad(60.0) : YsDegToRad(10.0));
		if (FSCOCKPITVIEW == viewPort.viewMode &&
			fabs(viewPort.viewHdg) < angleThr &&
			fabs(viewPort.viewPch) < angleThr)
		{
			return YSTRUE;
		}
		if (cfgPtr->showHudAlways == YSTRUE)
		{
			if (viewPort.viewMode == FSADDITIONALAIRPLANEVIEW ||
				viewPort.viewMode == FSOUTSIDEPLAYERPLANE ||
				viewPort.viewMode == FSFIXEDPOINTPLAYERPLANE ||
				viewPort.viewMode == FSVARIABLEPOINTPLAYERPLANE ||
				viewPort.viewMode == FSFROMTOPOFPLAYERPLANE ||
				viewPort.viewMode == FSPLAYERPLANEFROMSIDE ||
				viewPort.viewMode == FSOUTSIDEPLAYER2 ||
				viewPort.viewMode == FSOUTSIDEPLAYER3)
			{
				return YSTRUE;
			}
		}
	}
	return YSFALSE;
}

YSBOOL FsRender::CheckDrawPlayerMarker(FsViewPort& viewPort)
{
	if (cfgPtr->neverDrawAirplaneContainer == YSFALSE)
	{
		if (YSTRUE == sim->NeedToDrawGameInfo(viewPort)
			|| cfgPtr->drawPlayerNameAlways == YSTRUE)
		{
			return YSTRUE;
		}
	}
	return YSFALSE;
}

void FsRender::DrawHud(FsViewPort& viewPort, YsVec3 fakeViewPos, YsAtt3 instViewAtt)
{

	if (sim->GetPlayerObject()->IsAirplane() == YSTRUE)
	{
		const FsAirplane* playerPlane = sim->GetPlayerAirplane();
		const FsInstrumentIndication& inst = cockpitIndicationSet.inst;

		// HUD2 >>
		hud2->BeginDrawHud(fakeViewPos, playerPlane->GetAttitude());
		{
			YsAtt3 indicatedAttitude(
				cockpitIndicationSet.inst.heading,
				cockpitIndicationSet.inst.pitch,
				cockpitIndicationSet.inst.bank);
			hud2->DrawAttitude(
				1.0, 0.20, 0.03, 0.05,
				fakeViewPos, playerPlane->GetAttitude(), indicatedAttitude, fakeViewPos, instViewAtt);

			hud2->DrawCrossHair(0.2, 0.1, 0.03);

			hud2->DrawThrottle(-0.92, -0.6, 0.05, 0.38, inst.nEngine, inst.engineOutput, inst.afterBurner);

			hud2->DrawFuelLeft(-0.85, -0.6, 0.05, 0.38, inst.fuelRemain[0], inst.fuelCapacity[0]);

			if (YSTRUE == inst.hasVectorThrust)
			{
				hud2->DrawNozzle(-0.79, -0.6, 0.05, 0.38, inst.nozzleDirection);
			}

			hud2->DrawBank(inst.bank);
			{
				const FsVORIndication& nav = cockpitIndicationSet.nav[0];
				hud2->DrawHSI(0.0, -0.5, 0.25,
					inst.heading,
					(YSRESULT)nav.IsInRange(),
					nav.vorId,
					nav.IsTuned(),
					nav.IsILS(),
					nav.toFrom,
					nav.obs,
					nav.lateralDev,
					nav.glideSlopeDev,
					nav.IsDME(),
					nav.dme,
					nav.IsSelected(),
					YSTRUE,
					inst.headingBug,
					inst.headingBugSelected,
					nav.IsInop());
			}

			hud2->DrawAltitude(0.6, -0.2, 0.25, 0.8, inst.altitude);
			hud2->DrawVSI(0.85, -0.1, 0.2, 0.6, YsUnitConv::MtoFT(inst.verticalSpeed * 60.0));
			hud2->DrawAirSpeed(-0.85, -0.2, 0.25, 0.8, inst.airSpeed);

			if (YSTRUE == inst.hasRetractableGear)
			{
				hud2->DrawGear(0.6, -0.30, 0.25, 0.05, inst.gearPos);
			}
			hud2->DrawBrake(0.6, -0.37, 0.25, 0.05, inst.brake);
			hud2->DrawFlap(0.87, -0.6, 0.05, 0.38, inst.flaps);
			if (YSTRUE == inst.hasSpoiler)
			{
				hud2->DrawSpoiler(0.94, -0.6, 0.05, 0.38, inst.spoiler);
			}

			if (YSTRUE == inst.autoPilot)
			{
				if (long(sim->CurrentTime() * 2.0) % 2 == 0)
				{
					hud2->DrawAutoPilot(-0.6, -0.7, 0.2, 0.08, YSTRUE);
				}
			}

			hud2->DrawControlSurface(
				-0.6, -0.5, 0.2, 0.2,
				inst.elevator,
				inst.elevatorTrim,
				inst.aileron,
				inst.rudder);

			hud2->DrawElevatorTrim(-1.0, -0.7, 0.05, 0.60, inst.elevatorTrim);

			hud2->DrawMachAndG(-1.05, 0.2 - 0.02, 0.02, 0.03, inst.mach, inst.gForce);

			hud2->DrawTurnAndSlipIndicator(-1.25, 0.4, 0.25, inst.sideSlip, inst.turnRate);


			YsArray <int, 64> loading;
			playerPlane->Prop().GetWeaponConfig(loading);

			int gun = playerPlane->Prop().GetNumWeapon(FSWEAPON_GUN) + playerPlane->Prop().GetNumPilotControlledTurretBullet();
			if (0 < gun)
			{
				loading.Append(FSWEAPON_GUN);
				loading.Append(gun);
			}
			double smokeOil = playerPlane->Prop().GetSmokeOil();
			if (0.0 < smokeOil)
			{
				loading.Append(FSWEAPON_SMOKE);
				loading.Append((int)smokeOil);
			}
			hud2->DrawAmmo(-0.9, 0.9, 0.025, 0.04, cockpitIndicationSet.ammo, playerPlane->Prop().GetShouldJettisonWeapon());


			double ix = 1.25;
			double iy = 0.4;;
			double irad = 0.25;

			for (int navId = 1; navId < 2; navId++)
			{
				const FsVORIndication& nav = cockpitIndicationSet.nav[navId];
				if (YSTRUE == nav.IsInRange() || YSTRUE == nav.IsTuned())
				{
					hud2->DrawNav(
						ix, iy, irad,
						navId,
						(YSRESULT)nav.IsInRange(),
						nav.vorId,
						nav.IsTuned(),
						nav.IsILS(),
						nav.toFrom,
						nav.obs,
						nav.lateralDev,
						nav.glideSlopeDev,
						nav.IsDME(),
						nav.dme,
						nav.IsSelected(),
						nav.IsInop());
				}

				iy -= irad * 2.0;
			}

			{
				const FsADFIndication& adf = cockpitIndicationSet.adf[0];
				if (YSTRUE == adf.IsInRange() || YSTRUE == adf.IsTuned())
				{
					hud2->DrawAdf(
						ix, iy, irad,
						(YSRESULT)adf.IsInRange(),
						adf.ndbId,
						adf.IsTuned(),
						0.0,
						adf.bearing,
						adf.IsSelected(),
						adf.IsInop());
				}
			}

			double radarRange = playerPlane->Prop().GetCurrentRadarRange();

			if (YsEqual(radarRange, 0.0) != YSTRUE && cfgPtr->drawRWR == YSTRUE)
			{
				hud2->DrawRWRHUD(sim, sim->GetPlayerAirplane(), cfgPtr->radarAltitudeLimit, radarRange * 1852, 0.0, 0.0, 0.4);
			}
		}

		//draw HUD warnings
		if (playerPlane != NULL && playerPlane->Prop().IsActive())
		{
			if (bulletHolder->IsLockedOn(playerPlane) == YSTRUE)
			{
				hud2->DrawHUDText(0.0, 0.65, 0.025, 0.04, YsString("MISSILE"), YsRed());
			}
			else if (sim->IsLockedOn(playerPlane) == YSTRUE)
			{
				hud2->DrawHUDText(0.0, 0.65, 0.025, 0.04, YsString("LOCK WARNING"), YsYellow());
			}
			else if (playerPlane->Prop().GetFlightState() == FSSTALL)
			{
				hud2->DrawHUDText(0.0, 0.65, 0.025, 0.04, YsString("STALL"), YsYellow());
			}

			if (playerPlane->Prop().IsOutOfRunway() == YSTRUE)
			{
				hud2->DrawHUDText(0.0, 0.65, 0.025, 0.04, YsString("OVERRUN"), YsRed());
			}
		}

		hud2->EndDrawHud();
		// HUD2 <<
	}

	if (sim->GetPlayerObject()->IsAirplane() != YSTRUE)
	{
		FsGround* playerGround = sim->GetPlayerGround();
		int wid, hei;
		wid = windowSize.x();
		hei = windowSize.y();

		const double vel = playerGround->Prop().GetVelocity();

		const double kmph = YsUnitConv::MPStoKMPH(vel);
		const double mph = YsUnitConv::KMPHtoMPH(kmph);

		YsString msg;
		msg.Printf("%.0lf km/h = %.0lf mph", kmph, mph);
		FsDrawString(16, hei - 16, msg, hud->hudCol);

		if (playerGround->Prop().IsDrifting())
		{
			const int sx = wid / 2 - 72;
			const int sy = hei * 1 / 4 + 20;

			FsDrawString(sx, sy, "!!!! Skidding !!!!", YsRed());
		}

		hud2->BeginDrawHud(fakeViewPos, instViewAtt);

		hud2->DrawCrossHair(0.2, 0.1, 0.03);

		YsArray <int, 64> loading;
		playerGround->Prop().GetWeaponConfig(loading);
		hud2->DrawAmmo(-0.9, 0.9, 0.025, 0.04, cockpitIndicationSet.ammo);

		hud2->EndDrawHud();
	}
}

void FsRender::DrawHMD(FsViewPort& viewPort)
{
	//2d HUD
	// Everything in this function below this line is 2D elements
	FsSet2DDrawing();
	FsAirplane* playerPlane = sim->GetPlayerAirplane();
	int instDrawSwitch = sim->GetInstrumentDrawSwitch(viewPort);

	if (playerPlane != NULL && 0 != (instDrawSwitch & 1) && YSTRUE == sim->NeedToDrawInstrument(viewPort) && YSTRUE == playerPlane->Prop().CheckHUDVisible())
	{
		int sx, sy;
		sx = windowSize.x();
		sy = windowSize.y();
		
		YSBOOL autoPilot = (NULL != playerPlane->GetAutopilot() ? YSTRUE : YSFALSE);
		if (long(sim->CurrentTime() * 2.0) % 2 == 0)
		{
			hud->Draw(autoPilot, cockpitIndicationSet, playerPlane->Prop().GetShouldJettisonWeapon());
		}
		else
		{
			hud->Draw(YSFALSE, cockpitIndicationSet, playerPlane->Prop().GetShouldJettisonWeapon());
		}

		//draw VOR1
		int outRad = sx / 12;
		int inRad = outRad * 9 / 10;
		int cx = sx - outRad;
		int cy = 20 + (sx / 5) + outRad;

		FsVORIndication& nav = cockpitIndicationSet.nav[0];
		if (YSTRUE == nav.IsInRange())
		{
			if (YSTRUE == nav.IsILS())
			{
				FsILS::DrawOverlay(YsPi * 2.0 - nav.obs, nav.lateralDev, nav.glideSlopeDev, hud->hudCol);
			}

			FsHeadUpDisplay::DrawCircularFrame(cx, cy, outRad, hud->hudCol);
			FsHeadUpDisplay::DrawIls(
				cx, cy, outRad, inRad, hud->hudCol,
				nav.IsILS(),
				nav.lateralDev, nav.glideSlopeDev, nav.obs, nav.vorId, nav.toFrom,
				nav.IsDME(), nav.dme,
				nav.IsSelected());
		}
		else if (YSTRUE == nav.IsTuned())
		{
			FsHeadUpDisplay::DrawCircularFrame(cx, cy, outRad, hud->hudCol);
			FsHeadUpDisplay::DrawIls(
				cx, cy, outRad, inRad, hud->hudCol,
				YSFALSE, // isIls
				0.0, 0.0, nav.obs, nav.vorId, 0,
				nav.IsDME(), nav.dme,
				nav.IsSelected());
		}


		//draw VOR2
		outRad = sx / 12;
		inRad = outRad * 9 / 10;
		cx = sx - outRad;
		cy = 20 + (sx / 5) + outRad * 3;

		nav = cockpitIndicationSet.nav[1];
		if (YSTRUE == nav.IsInRange())
		{
			FsHeadUpDisplay::DrawCircularFrame(cx, cy, outRad, hud->hudCol);
			FsHeadUpDisplay::DrawVor(
				cx, cy, outRad, inRad, hud->hudCol,
				nav.IsILS(), nav.lateralDev, nav.obs, nav.vorId, nav.toFrom,
				nav.IsDME(), nav.dme, nav.IsSelected());
		}
		else if (YSTRUE == nav.IsTuned())
		{
			FsHeadUpDisplay::DrawCircularFrame(cx, cy, outRad, hud->hudCol);
			FsHeadUpDisplay::DrawVor(
				cx, cy, outRad, inRad, hud->hudCol,
				YSFALSE, // isIls
				0.0, nav.obs, nav.vorId, 0,
				nav.IsDME(), nav.dme, nav.IsSelected());
		}


		//draw ADF
		outRad = sx / 12;
		cx = sx - outRad;
		cy = 20 + (sx / 5) + outRad * 5;

		const FsADFIndication& adf = cockpitIndicationSet.adf[0];
		if (YSTRUE == adf.IsInRange())
		{
			FsHeadUpDisplay::DrawCircularFrame(cx, cy, outRad, hud->hudCol);
			FsHeadUpDisplay::DrawAdf(cx, cy, outRad, hud->hudCol, -adf.bearing, adf.ndbId, adf.IsSelected());
		}
		else if (adf.IsTuned() == YSTRUE)
		{
			FsHeadUpDisplay::DrawCircularFrame(cx, cy, outRad, hud->hudCol);
			FsHeadUpDisplay::DrawAdf(cx, cy, outRad, hud->hudCol, -adf.bearing, adf.ndbId, adf.IsSelected());
		}

		//warnings
		if (playerPlane->Prop().IsActive() == YSTRUE)
		{
			int cx, cy;
			cx = sx / 2;
			cy = sy / 2;

			if (bulletHolder->IsLockedOn(playerPlane) == YSTRUE)
			{
				cx -= 40;
				FsDrawString(cx, cy, "!!MISSILE!!", YsRed());
			}
			else if (sim->IsLockedOn(playerPlane) == YSTRUE)
			{
				cx -= 80;
				FsDrawString(cx, cy, "!!YOU ARE LOCKED ON!!", YsRed());
			}
			else if (playerPlane->Prop().GetFlightState() == FSSTALL)
			{
				sx -= 30;
				FsDrawString(cx, cy, "STALL", YsYellow());
			}

			if (playerPlane->Prop().IsOutOfRunway() == YSTRUE)
			{
				int px, py;
				px = sx / 2 - 72;
				py = sy * 1 / 4 + 20;

				FsDrawString(px, py, "!!!!UNPAVED FIELD!!!!", YsRed());
				py += 20;
				FsDrawString(px, py, "!!!!   OVERRUN   !!!!", YsRed());
			}
		}

		if (playerPlane->Prop().IsActive() != YSTRUE)
		{
			int px, py;
			px = sx / 2 - 40;
			py = sy * 1 / 4 + 20;

			if (playerPlane->Prop().GetDiedOf() == FSDIEDOF_TAILSTRIKE)
			{
				FsDrawString(px, py, "TAIL STRIKE!!", YsRed());
			}
			else if (playerPlane->Prop().GetDiedOf() == FSDIEDOF_OVERRUN)
			{
				FsDrawString(px, py, "OVERRUN!!", YsRed());
			}
		}
	}

}

void FsRender::DrawInst(YsVec3 fakeViewPos, YsVec3 localViewPos)
{

	//draw inst 3d
	const FsAirplane* playerPlane = sim->GetPlayerAirplane();
	if (NULL != playerPlane)
	{
		FsInstrumentPanel* instPanel = playerPlane->instPanel;

		instPanel->BeginDraw3d(fakeViewPos, localViewPos, playerPlane->Prop());
		instPanel->Draw3d(playerPlane->Prop(), cockpitIndicationSet);

		const FsInstrumentIndication& inst = cockpitIndicationSet.inst;

		for (int navId = 0; navId < 2; navId++)
		{
			const FsVORIndication& nav = cockpitIndicationSet.nav[navId];

			instPanel->DrawNav3d(
				nav.navId,
				(YSRESULT)nav.IsInRange(),
				nav.vorId,
				nav.IsTuned(),
				nav.IsILS(),
				nav.toFrom,
				nav.obs,
				nav.lateralDev,
				nav.glideSlopeDev,
				nav.IsDME(),
				nav.dme,
				nav.IsSelected(),
				nav.IsInop());

			if (0 == navId && YSTRUE == instPanel->HasHSI())
			{
				instPanel->DrawHsi3d(
					inst.heading,
					(YSRESULT)nav.IsInRange(),
					nav.vorId,
					nav.IsTuned(),
					nav.IsILS(),
					nav.toFrom,
					nav.obs,
					nav.lateralDev,
					nav.glideSlopeDev,
					nav.IsDME(),
					nav.dme,
					nav.IsSelected(),
					YSTRUE,
					inst.headingBug,
					inst.headingBugSelected,
					nav.IsInop());
			}
		}

		{
			const FsADFIndication& adf = cockpitIndicationSet.adf[0];

			instPanel->DrawAdf3d(
				(YSRESULT)adf.IsInRange(),
				adf.ndbId,
				adf.IsTuned(),
				0.0,
				adf.bearing,
				adf.IsSelected(),
				adf.IsInop());
		}

		instPanel->EndDraw3d();
	}
}

void FsRender::DrawRadar(FsViewPort& viewPort)
{
	FsHorizontalRadar radar;
	const FsAirplane* playerPlane = sim->GetPlayerAirplane();
	const FsGround* playerGround = sim->GetPlayerGround();
	int wid, hei;
	wid = windowSize.x();
	hei = windowSize.y();

	if (playerPlane != NULL)
	{
		double radarRange;

		radarRange = playerPlane->Prop().GetCurrentRadarRange();

		if (YsEqual(radarRange, 0.0) != YSTRUE)
		{
			long radarSize = wid / 5;

			long x1 = wid - radarSize - 10;
			long y1 = 10;
			long x2 = wid - 10;
			long y2 = 10 + radarSize;

			switch (playerPlane->Prop().GetSelectedWeaponPerformance().category)
			{
			default:
				if (cfgPtr->drawCircleRadar == YSTRUE)
				{
					radar.DrawCircular(sim, (x1 + x2) / 2, (y1 + y2) / 2, radarSize / 2, radarRange, *playerPlane, 0, cfgPtr->radarAltitudeLimit);
				}
				else
				{
					radar.Draw(sim, x1, y1, x2, y2, radarRange, *playerPlane, 0, cfgPtr->radarAltitudeLimit);
				}
				break;
			case FSWEAPONCAT_ANTIGROUNDMISSILE:
				if (cfgPtr->drawCircleRadar == YSTRUE)
				{
					radar.DrawCircular(sim, (x1 + x2) / 2, (y1 + y2) / 2, radarSize / 2, radarRange, *playerPlane, 1, cfgPtr->radarAltitudeLimit);
				}
				else
				{
					radar.Draw(sim, x1, y1, x2, y2, radarRange, *playerPlane, 1, cfgPtr->radarAltitudeLimit);
				}
				break;
			case FSWEAPONCAT_FREEFALL:
				if (cfgPtr->drawCircleRadar == YSTRUE)
				{
					radar.DrawCircular(sim, (x1 + x2) / 2, (y1 + y2) / 2, radarSize / 2, radarRange, *playerPlane, 2, cfgPtr->radarAltitudeLimit);
				}
				else
				{
					radar.Draw(sim, x1, y1, x2, y2, radarRange, *playerPlane, 2, cfgPtr->radarAltitudeLimit);
				}
				break;
			}
		}
	}

	if (playerGround != NULL)
	{
		const double radarRange = 10.0; // 10 nm miles
		long radarSize = wid / 5;

		long x1 = wid - radarSize - 10;
		long y1 = 10;
		long x2 = wid - 10;
		long y2 = 10 + radarSize;

		radar.DrawBasic(sim, x1, y1, x2, y2, radarRange, *playerGround, playerGround->GetPosition(), viewPort.viewAttitude, 0, cfgPtr->radarAltitudeLimit);
	}
}

void FsRender::DrawReticles(FsViewPort& viewPort, FsProjection& proj)
{
	//SimDrawGunAim
		const FsExistence* playerObj = sim->GetPlayerObject();
		YSBOOL hasLeadGunSight = (NULL != sim->GetPlayerAirplane() ? sim->GetPlayerAirplane()->Prop().GetLeadGunSight() : YSTRUE);

		if (playerObj != NULL &&
			playerObj->GetSelectedWeaponType() == FSWEAPON_GUN &&
			YSTRUE == hasLeadGunSight)
		{
			const FsAirplane* target;
			YsVec3 aim;
			if (sim->PassGunAim(target, aim) == YSOK)
			{
				YsVec3 pos;
				YsAtt3 att;
				YsMatrix4x4 mat;

				if (FSEX_GROUND == playerObj->GetType())
				{
					const FsGround* playerGround = (const FsGround*)playerObj;
					pos = playerObj->GetPosition();
					att = playerGround->Prop().GetAaaAim();
					mat.Translate(pos);
					mat.Rotate(att);
					mat.Invert();
				}
				else
				{
					pos = playerObj->GetPosition();
					att = playerObj->GetAttitude();
					mat = playerObj->GetInverseMatrix();
				}

				hud->DrawCircleContainer(mat, att, aim, target->GetPosition(), YsRed(), "", NULL, YSTRUE, 0, 30);
			}
		}

		const FsAirplane* playerPlane = sim->GetPlayerAirplane();
		if (playerPlane != NULL &&
			playerPlane->Prop().GetHasPilotControlledTurret() == YSTRUE)
		{
			YsVec3 dir, aim, cock;
			if (playerPlane->Prop().GetFirstPilotControlledTurretDirection(dir) == YSOK)
			{
				YsVec3 pos;
				YsAtt3 att;
				YsMatrix4x4 mat;

				pos = playerPlane->Prop().GetPosition();
				att = playerPlane->Prop().GetAttitude();
				mat = playerPlane->Prop().GetInverseMatrix();

				playerPlane->Prop().GetCockpitPosition(cock);
				playerPlane->Prop().GetMatrix().Mul(cock, cock, 1.0);

				aim = cock + dir * 100.0;
				hud->DrawCrossDesignator2(mat, att, aim, aim, hud->hudCol, YSFALSE);
			}
		}

	//SimDrawBombingAim

		auto& viewPoint = viewPort.viewPoint;
		auto& viewAttitude = viewPort.viewAttitude;

		const YsMatrix4x4* mat;

		mat = &playerPlane->Prop().GetInverseMatrix();

		if (playerPlane != NULL &&
			(playerPlane->Prop().GetSelectedWeaponPerformance().category == FSWEAPONCAT_FREEFALL) &&
			((fabs(userInput->viewHdg) < YsDegToRad(10.0) && fabs(userInput->viewPch) < YsDegToRad(10.0)) ||
				viewPort.viewMode == FSBOMBINGVIEW))
		{
			YsVec3 estimated;
			if (playerPlane->Prop().ComputeEstimatedBombLandingPosition(estimated, *weather) == YSOK)
			{
				YsVec3 root;
				root.Set(0.0, 0.0, 10.0);

				playerPlane->Prop().GetAttitude().Mul(root, root);

				root += viewPoint;

				hud->DrawCircleContainer(*mat, viewAttitude, estimated, root, hud->hudCol, "BOMB", NULL, YSTRUE, 0, 30);
			}
		}
}

void FsRender::DrawCautionWarning()
{
	//currently baked into HUDs
}

void FsRender::DrawBlackout(FsViewPort& viewPort)
{
}

void FsRender::DeconflictMarkers()
{
	//Offset text on player circles to not overlap
}

void FsRender::DrawMarker(FsViewPort& viewPort)
{
	auto& viewPoint = viewPort.viewPoint;
	auto& viewAttitude = viewPort.viewAttitude;

	const YsVec3* trg;
	YsMatrix4x4 mat;
	double spd;
	YsString caption;
	FsAirplane* air;
	double showUserNameDistSq;

	if (cfgPtr->showUserName == 2 || sim->GetShowUserNameMasterSwitch() != YSTRUE)  // 2005/09/14
	{
		return;
	}
	if (cfgPtr->showUserName >= 4)
	{
		showUserNameDistSq = (double)cfgPtr->showUserName;
		showUserNameDistSq *= showUserNameDistSq;
	}
	else
	{
		showUserNameDistSq = YsInfinity;
	}

	mat.Translate(viewPoint);
	mat.Rotate(viewAttitude);
	mat.Invert();

	const FsExistence* playerObj = sim->GetPlayerObject();
	if (playerObj != NULL)
	{
		air = NULL;
		while ((air = sim->FindNextAirplane(air)) != NULL)
		{
			if (air->IsAlive() == YSTRUE && sim->IsPlayerAirplane(air) != YSTRUE)
			{
				trg = &air->GetPosition();

				if (cfgPtr->showUserName >= 4 && (*trg - viewPoint).GetSquareLength() > showUserNameDistSq)
				{
					continue;
				}


				double altLimit;
				altLimit = cfgPtr->radarAltitudeLimit + 1000.0 * (1.0 - air->Prop().GetRadarCrossSection());
				if ((*trg - viewPoint).GetSquareLength() >= 1000.0 * 1000.0 && trg->y() < altLimit)
				{
					continue;
				}

				spd = air->Prop().GetSpeed();
				if (FSEX_AIRPLANE == playerObj->GetType())
				{
					spd = spd - ((FsAirplane*)playerObj)->Prop().GetSpeed();
				}
				spd = spd * 3600.0 / 1800.0;

				const char* spdFmt = (10.0 > fabs(spd) ? "%+.1lfkt" : "%+.0lfkt");
				YsString spdTxt;
				spdTxt.Printf(spdFmt, spd);

				if (air->name[0] == 0)
				{
					caption = spdTxt;
				}
				else
				{
					if (16 >= air->name.Strlen())
					{
						caption.Printf("[%s]%s", (const char*)air->name, (const char*)spdTxt);
					}
					else
					{
						YsString tmpName;
						tmpName = air->name;
						tmpName.SetLength(16);
						tmpName.Append("...");
						caption.Printf("[%s]%s", (const char*)tmpName, (const char*)spdTxt);
					}
				}
				if (air->iff != playerObj->iff)
				{
					hud->DrawCircleContainer(mat, viewAttitude, *trg, *trg, hud->hudCol, caption, air->actualIdName, YSFALSE, 0, 30);
				}
				else
				{
					hud->DrawCircleContainer(mat, viewAttitude, *trg, *trg, YsWhite(), caption, air->actualIdName, YSFALSE, 0, 30);
				}

				FSWEAPONTYPE woc = FSWEAPON_NULL;
				FsWeapon::FsWeaponPerformance wepPerf;
				YSHASHKEY airTargetKey = YSNULLHASHKEY;
				double range = 0.0;
				switch (playerObj->GetType())
				{
				case FSEX_AIRPLANE:
					woc = ((FsAirplane*)playerObj)->Prop().GetSelectedWeaponType();
					wepPerf = ((FsAirplane*)playerObj)->Prop().GetSelectedWeaponPerformance();
					airTargetKey = ((FsAirplane*)playerObj)->Prop().GetAirTargetKey();
					break;
				case FSEX_GROUND:
					woc = ((FsGround*)playerObj)->Prop().GetSelectedWeaponType();
					wepPerf = ((FsGround*)playerObj)->Prop().GetSelectedWeaponPerformance();
					airTargetKey = ((FsGround*)playerObj)->Prop().GetAirTargetKey();
					break;
				}

				if (wepPerf.targetAir == YSTRUE &&
					air->SearchKey() == airTargetKey)
				{
					double distance;
					distance = (air->GetPosition() - playerObj->GetPosition()).GetLength();

					if (distance < wepPerf.flightRange / 2.0)
					{
						const YsColor* col;
						col = (int(sim->CurrentTime() * 2.0) & 1 ? &YsRed() : &hud->hudCol);
						hud->DrawCircleContainer(mat, viewAttitude, *trg, *trg, *col, "", NULL, YSFALSE, 90, 90);
					}
					else if (distance < wepPerf.flightRange)
					{
						hud->DrawCircleContainer(mat, viewAttitude, *trg, *trg, YsYellow(), "", NULL, YSFALSE, 90, 90);
					}
					else if (distance < wepPerf.trackRange)
					{
						hud->DrawCircleContainer(mat, viewAttitude, *trg, *trg, hud->hudCol, "", NULL, YSFALSE, 90, 90);
					}
				}
			}
		}

		if (FSEX_AIRPLANE == playerObj->GetType())
		{
			const FsAirplane* playerPlane = (const FsAirplane*)playerObj;

			FsGround* gnd;
			gnd = sim->FindGround(playerPlane->Prop().GetGroundTargetKey());
			if (gnd != NULL && playerPlane->Prop().GetSelectedWeaponPerformance().targetGnd == YSTRUE)
			{
				double distance;
				distance = (gnd->GetPosition() - playerPlane->GetPosition()).GetLength();
				if (distance < playerPlane->Prop().GetSelectedWeaponPerformance().flightRange)
				{
					const YsColor* col;
					col = (int(sim->CurrentTime() * 2.0) & 1 ? &YsRed() : &hud->hudCol);
					hud->DrawCircleContainer
					(mat, viewAttitude, gnd->GetPosition(), gnd->GetPosition(), *col, "SHOOT", NULL, YSFALSE, 45, 90);
				}
				else if (distance < playerPlane->Prop().GetSelectedWeaponPerformance().trackRange)
				{
					hud->DrawCircleContainer
					(mat, viewAttitude, gnd->GetPosition(), gnd->GetPosition(), YsYellow(), "", NULL, YSFALSE, 45, 90);
				}
			}
		}

		for (FsGround* gnd = NULL; NULL != (gnd = sim->FindNextGround((FsGround*)gnd)); )
		{
			if (gnd->IsAlive() == YSTRUE && playerObj->iff != gnd->iff && gnd->Prop().IsNonGameObject() != YSTRUE)
			{
				if ((gnd->GetPosition() - playerObj->GetPosition()).GetSquareLength() < YsSqr(5000.0))
				{
					hud->DrawCrossDesignator
					(mat, viewAttitude, gnd->GetPosition(), gnd->GetPosition(), hud->hudCol, YSFALSE);
				}
			}
		}
	}
}



//DrawGUI
void FsRender::DrawFPS()
{
	if (cfgPtr->showFps == YSTRUE)
	{
		nFrameForFpsCount++;
		auto fpsTimer = FsSubSecondTimer();

		if (nextFpsUpdateTime < fpsTimer)
		{
			auto dtMS = fpsTimer - lastFpsUpdateTime;
			double dt = (double)dtMS / 1000.0;
			fps = (double)nFrameForFpsCount / dt;
			nFrameForFpsCount = 0;
			lastFpsUpdateTime = fpsTimer;
			nextFpsUpdateTime = fpsTimer + 500;
		}
		
		char str[256];
		sprintf(str, "%.2lf FPS", fps);
		FsDrawString(0, windowSize.y() - 2, str, YsWhite());
	}
}

void FsRender::DrawPreFlightScreen(FsViewPort& viewPort)
{
	if (nullptr != sim->centerJoystick)
	{
		sim->centerJoystick->Draw();
	}
}

void FsRender::DrawGUIDialog()
{
	FsSet2DDrawing();

	if (sim->showReplayDlg == YSTRUE && sim->replayDlg != NULL)
	{
		sim->replayDlg->Show();
	}

	if (FsIsMainWindowActive() == YSTRUE)
	{
		const FsGuiDialog* dlg = sim->GetCurrentInFlightDialog();
		if (NULL != dlg)
		{
			dlg->Show();
		}
	}

	if (sim->contDlg != NULL)
	{
		sim->contDlg->Show();
	}

	FsFlushScene();
}

void FsRender::DrawTimedMessage()
{
	// SYSTEM MESSAGE
	if (FsIsMainWindowActive() == YSTRUE)
	{
		char* replaySpeed = nullptr; //later replace with world clock fsclock object pointer
		int escCount = 0;
		FsTimedMessage* timedMessage = nullptr; //in future, chat object for timedmessage, containing chatLine, containing timestamp, sender, username, chat message, formatting options (public, DM, etc)
		sim->GetMessages(replaySpeed, escCount, timedMessage);
	
		int i;
		int sx, sy;
		sx = 20;
		sy = 6 + fsAsciiRenderer.GetFontHeight();

		if (userInput->GetSensitivity() < 0.99)
		{
			YsString str;
			str.Printf("Stick Sensitivity: %.2lf", userInput->GetSensitivity());
			FsDrawString(sx, sy, str, YsWhite());
			sy += fsAsciiRenderer.GetFontHeight();
		}

		if (escCount > 0)
		{
			FsDrawString(sx, sy, "Press ESC Once More to Quit", YsGreen());
			sy += fsAsciiRenderer.GetFontHeight();
		}
		else
		{
			if (sim->GetPlayerAirplane() != NULL && sim->GetPlayerAirplane()->Prop().GetFlightState() == FSGROUNDSTATIC)
			{
				FsDrawString(sx, sy, "Press ESC Twice to Terminate the Simulation", YsGreen());
				sy += fsAsciiRenderer.GetFontHeight();
			}
		}

		if (replaySpeed != nullptr && replaySpeed[0] != 0) //Replay playback speed text
		{
			FsDrawString(sx, sy, replaySpeed, YsGreen());
			sy += fsAsciiRenderer.GetFontHeight();
		}

		if (timedMessage != nullptr)
		{
			for (i = 0; i < sim->FSNUMTIMEDMESSAGE; i++) //Chat. Create new in gui/fschat.cpp
			{
				if (timedMessage[i].timeRemain > YsTolerance)
				{
					FsDrawString(sx, sy, timedMessage[i].wstr, YsGreen());
					sy += fsUnicodeRenderer.GetFontHeight();
				}
			}
		}
	}
}

void FsRender::DrawDataOverlay(FsViewPort& viewPort)
{
	//cockpit view joystick icon
	if (viewPort.viewMode == FSCOCKPITVIEW && cfgPtr->drawVirtualJoystick == YSTRUE)
	{
		YsVec3 jsPos, jsUv, jsEv;
		YsAtt3 jsAtt;

		jsPos.Set(-3.0, -1.0, 5.0);
		jsAtt.Set(0.0, YsDegToRad(15.0), 0.0);

		// Memo: New FsVisual::Draw assumes that the viewpoint is at the origin looking straight ahead.
		// Doesn't have to transform it with viewPoint and viewAttitude.
		userInput->DrawJoystick(jsPos, jsAtt);
	}

	// Everything in this function below this line is 2D elements
	FsSet2DDrawing();

	if (sim->GetPlayerAirplane() != NULL)
	{
		if (YSTRUE == sim->NeedToDrawInstrument(viewPort))
		{
			// Draw structural integrity
			int sx, sy;
			const int wid = windowSize.x() / 4;

			sx = windowSize.x()/2;

			const double percent = YsGreater(0.0, 100.0 * (double)sim->GetPlayerAirplane()->Prop().GetCurrentHealth() / (double)sim->GetPlayerAirplane()->GetDefaultHealth());

			YsColor col;
			if (50.0 < percent)
			{
				col = YsGreen();
			}
			else if (25.0 < percent)
			{
				col = YsYellow();
			}
			else
			{
				col = YsRed();
			}
			const int barWid = (int)((double)wid * (double)percent / 100.0);
			FsDrawRect(sx - barWid / 2, 0, sx + barWid / 2, 4, col, YSTRUE);

			FsDrawRect(sx - wid / 2, 0, sx + wid / 2, 4, hud->hudCol, YSFALSE);
		}
	}



	// SYSTEM MESSAGE
	if (FsIsMainWindowActive() == YSTRUE)
	{
		int i;
		int sx, sy;
		sx = 20;
		sy = 6 + fsAsciiRenderer.GetFontHeight();

		if (sim->Paused() == YSTRUE)
		{
			FsDrawString(sx, sy, "*** PAUSE ***", YsWhite());
			sy += fsAsciiRenderer.GetFontHeight();
		}

		if (camera->mainViewPort->viewMode == FSGHOSTVIEW)
		{
			YsString str;
			str.Printf(str, "%.1lf m/s", camera->ghostViewSpeed);
			FsDrawString(sx, sy, str, YsGreen());
			sy += fsAsciiRenderer.GetFontHeight();
		}

		sim->GetSubMenu()->Draw(sim, *cfgPtr, sx, sy);

		//This is something to do with replay editing, but showTimeMarker is always YSFALSE
		//Excluding it, to be replaced by updated replay editing UI
		/*if (sim->showTimeMarker == YSTRUE)
		{
			int i;
			for (i = 0; i < sim->FSNTIMEMARKER; i++)
			{
				char str[256], buf[256];
				YsOptimizeDoubleString(str, sim->timeMarker[i]);
				sprintf(buf, "MK%d:%s", i, str);
				FsDrawString(sx, sy, buf, YsGreen());
				sy += fsAsciiRenderer.GetFontHeight();
			}
		}*/


		// Playtime clock
		//Used to show always during replay. Now, show only if replay dialog visible
		//if (runLoop->showTimer == YSTRUE)
		if (sim->showReplayDlg == YSTRUE)
		{
			int s1x, s1y, s2x, s2y;
			char str[256];

			s1x = windowSize.x();
			s1y = windowSize.y();
			s2x = s1x;
			s2y = s1y;

			s1x = s1x - 64;
			s1y = 0;
			s2y = 24;
			FsDrawRect(s1x, s1y, s2x, s2y, YsWhite(), YSTRUE);

			s1x += 8;
			s1y = 20;
			sprintf(str, "%.2lf", sim->CurrentTime());
			FsDrawString(s1x, s1y, str, YsBlack());
		}
	}
}
