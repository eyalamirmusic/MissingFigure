#pragma once

#include <Core/CameraView.h>
#include <Core/MeshData.h>
#include <Span/SpanPanel.h>
#include <Traversal/SurfaceNetwork.h>

#include <string>
#include <string_view>

namespace MissingFigure
{
// The panel stands on the lip of the pier, over the origin, and crosses toward -z.
// Everything is in metres; the towpath is at y 0.
struct CanalAnchor
{
    std::string id;

    // Feet on the ground, facing the way someone arriving or stopping there would.
    Frame frame;

    // The walkable patch it stands on.
    std::string patch;
};

struct CanalLayout
{
    const CanalAnchor* findAnchor(std::string_view id) const;

    // Everything that never moves but the water, all of it closed solids.
    MeshData stone;

    // A flat slab whose marks run with the flow.
    MeshData water;

    // Turns about its frame's right; the frame is the middle of the axle.
    MeshData wheel;
    Frame wheelFrame;

    // The one relief bird that can leave. Without it its arch stands empty and
    // finished. The frame is at the foot of the arch, its forward into the wall.
    MeshData bird;
    Frame birdFrame;

    // The blank sheet on the retaining wall that the desk's page arrives through,
    // to be walked on by something flat. Not part of the network.
    FloorPatch deskMargin;

    // The doorway drawn on that sheet: on the ground in the sheet's face, facing west
    // out of the canal. Its leaf is shut, and goes with whatever a passage of the
    // usual width and height cuts away. The ground before it is "towpath.west".
    Frame shoreDoor;

    // The shut door at the back of the yard's shed, in the same way: on the ground in
    // its face, facing south out of the canal. The ground before it is "mill.shed".
    Frame fieldsDoor;

    Vector<CanalAnchor> anchors;
};

// Built once, on first use.
const CanalLayout& canalLayout();

// Its landings are the lip of the pier and the lowest tread of the far stair.
const SpanPanel& canalSpanPanel();

// The same ids either way; the span's own "span.foot", "span.stair" and "span.head"
// are only there once it is built. A walker's pose carries over between the two, and
// to a threshold that ends this far short of the panel to leave room for a cove.
SurfaceNetwork canalNetwork(bool spanBuilt, float shortOfPanel = 0.f);
} // namespace MissingFigure
