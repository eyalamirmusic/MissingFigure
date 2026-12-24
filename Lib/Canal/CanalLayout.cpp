#include "CanalLayout.h"

#include "CanalParts.h"

#include <cassert>

namespace MissingFigure
{
const CanalAnchor* CanalLayout::findAnchor(std::string_view id) const
{
    for (const auto& candidate: anchors)
        if (candidate.id == id)
            return &candidate;

    return nullptr;
}

const SpanPanel& canalSpanPanel()
{
    static const auto panel = []
    {
        using namespace CanalPlan;
        auto edgeAt = [](float height, float d)
        {
            return LandingEdge {at(-spanHalfWidth, height, d),
                                at(spanHalfWidth, height, d)};
        };

        auto plan =
            SpanPlan::between(edgeAt(quay, 0.f), edgeAt(farTread, spanReach));
        assert(plan.has_value());
        return SpanPanel {*plan};
    }();

    return panel;
}

const CanalLayout& canalLayout()
{
    static const auto layout = []
    {
        auto result = CanalLayout {};
        auto builder = CanalBuilder {result.stone};

        addCountry(builder);
        addNearBank(builder);
        addFarBank(builder);
        addEastBank(builder);
        addBridge(builder);
        addHouses(builder);
        addMill(builder);
        addBirdWall(builder);
        addBoats(builder);
        addMooringRings(builder);
        addYardParapet(builder);
        addShed(builder);

        result.water = buildCanalWater();
        result.wheel = buildMillWheel();
        result.wheelFrame = millWheelFrame();
        result.bird = buildReliefBird();
        result.birdFrame = reliefBirdFrame();
        result.deskMargin = canalDeskMargin();
        result.shoreDoor = canalShoreDoor();
        result.fieldsDoor = canalFieldsDoor();
        result.anchors = canalAnchors();
        return result;
    }();

    return layout;
}
} // namespace MissingFigure
