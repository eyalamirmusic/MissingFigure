#pragma once

#include "CanalBuilder.h"
#include "CanalLayout.h"

namespace MissingFigure
{
void addNearBank(CanalBuilder& builder);
void addFarBank(CanalBuilder& builder);
void addEastBank(CanalBuilder& builder);
void addBridge(CanalBuilder& builder);
void addHouses(CanalBuilder& builder);
void addMill(CanalBuilder& builder);
void addCountry(CanalBuilder& builder);
void addBoats(CanalBuilder& builder);
void addMooringRings(CanalBuilder& builder);

// With a gap in it, and the shed that the gap leads into.
void addYardParapet(CanalBuilder& builder);
void addShed(CanalBuilder& builder);

// The wall under the garden, in white birds; one arch is left empty.
void addBirdWall(CanalBuilder& builder);
MeshData buildReliefBird();
Frame reliefBirdFrame();

MeshData buildMillWheel();
Frame millWheelFrame();

MeshData buildCanalWater();

Vector<CanalAnchor> canalAnchors();
FloorPatch canalDeskMargin();
Frame canalShoreDoor();
Frame canalFieldsDoor();
} // namespace MissingFigure
