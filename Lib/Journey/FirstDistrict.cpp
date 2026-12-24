#include "WorldGraph.h"

namespace MissingFigure
{
namespace
{
WorldDistrict courtDistrict()
{
    return {
        .places =
            {{.id = "court.stairs",
              .district = "court",
              .scene = "court",
              .anchor = "figure.A1",
              .patches = {""},
              .map = {MapEmblem::StairTriangle,
                      {-0.235f, 0.165f},
                      0.27f,
                      {-0.075f, 0.105f}}},
             {.id = "court.garden",
              .district = "court",
              .scene = "court",
              .anchor = "garden.opening",
              .patches = {"garden", "terrace"},
              .map = {MapEmblem::Garden, {-0.475f, 0.265f}, 0.17f, {-0.45f, 0.13f}}},
             {.id = "court.mill-door",
              .district = "court",
              .scene = "court",
              .anchor = "mill.opening",
              .patches = {"mill", "court.mill"},
              .map =
                  {MapEmblem::LowDoor, {-0.475f, -0.02f}, 0.13f, {-0.375f, -0.05f}}},
             {.id = "court.book-landing",
              .district = "court",
              .scene = "court",
              .anchor = "reader.balustrade",
              .patches = {"reader"},
              .map =
                  {MapEmblem::OpenBook, {0.045f, 0.305f}, 0.16f, {0.02f, 0.205f}}}},
        .paths = {{.id = "garden-stair",
                   .from = "court.stairs",
                   .to = "court.garden",
                   .bends = {{-0.37f, 0.255f}}},
                  {.id = "mill-stair",
                   .from = "court.stairs",
                   .to = "court.mill-door",
                   .bends = {{-0.36f, 0.045f}}},
                  {.id = "reader-stair",
                   .from = "court.stairs",
                   .to = "court.book-landing",
                   .bends = {{-0.09f, 0.285f}}}}};
}

WorldDistrict deskDistrict()
{
    return {.places = {{.id = "desk.page",
                        .district = "desk",
                        .scene = "desk",
                        .patches = {""},
                        .map = {MapEmblem::TiledPage,
                                {0.365f, 0.22f},
                                0.30f,
                                {0.205f, 0.115f}}},
                       {.id = "desk.margin",
                        .district = "desk",
                        .scene = "desk",
                        .patches = {"margin"},
                        .map = {MapEmblem::CurlingMargin,
                                {0.49f, 0.005f},
                                0.15f,
                                {0.375f, 0.015f}}}},
            .paths = {{.id = "book-landing",
                       .from = "court.book-landing",
                       .to = "desk.page",
                       .fromAnchor = "reader.balustrade",
                       .bends = {{0.16f, 0.27f}}},
                      {.id = "page-edge",
                       .from = "desk.page",
                       .to = "desk.margin",
                       .bends = {{0.485f, 0.09f}}}}};
}

WorldDistrict canalDistrict()
{
    return {
        .places =
            {{.id = "canal.towpath",
              .district = "canal",
              .scene = "canal",
              .anchor = "door.relativity",
              .patches = {""},
              .map =
                  {MapEmblem::Bridge, {0.245f, -0.165f}, 0.17f, {0.12f, -0.075f}}},
             {.id = "canal.panel",
              .district = "canal",
              .scene = "canal",
              .anchor = "service.ledge",
              .patches = {"service", "spur", "span.threshold", "panel", "margin"},
              .map = {MapEmblem::LizardPanel,
                      {-0.12f, -0.115f},
                      0.19f,
                      {-0.255f, -0.115f}}},
             {.id = "canal.mill",
              .district = "canal",
              .scene = "canal",
              .anchor = "mill.yard",
              .patches = {"mill"},
              .map = {MapEmblem::Mill, {0.455f, -0.26f}, 0.21f, {0.28f, -0.335f}}},
             {.id = "canal.far-stair",
              .district = "canal",
              .scene = "canal",
              .anchor = "terrace.stairhead",
              .patches = {"terrace", "far"},
              .map = {MapEmblem::BrokenStair,
                      {0.02f, -0.315f},
                      0.15f,
                      {0.125f, -0.33f}}},
             {.id = "canal.span",
              .district = "canal",
              .scene = "canal",
              .patches = {"span"},
              .map =
                  {MapEmblem::Crease, {-0.195f, -0.235f}, 0.06f, {-0.19f, -0.245f}}},
             {.id = "canal.underside",
              .district = "canal",
              .scene = "canal",
              .anchor = "underside.garden",
              .patches = {"under", "span.underside"},
              .map = {MapEmblem::BirdArch,
                      {-0.345f, -0.305f},
                      0.17f,
                      {-0.2f, -0.35f}}}},
        .paths = {{.id = "low-door",
                   .from = "court.mill-door",
                   .to = "canal.towpath",
                   .fromAnchor = "mill.opening",
                   .toAnchor = "door.relativity",
                   .bends = {{-0.33f, -0.03f},
                             {-0.12f, -0.02f},
                             {0.09f, -0.08f},
                             {0.16f, -0.155f}}},
                  {.id = "margin-shore",
                   .from = "desk.margin",
                   .to = "canal.towpath",
                   .toAnchor = "margin.desk",
                   .bends = {{0.38f, -0.015f}, {0.27f, -0.025f}, {0.185f, -0.13f}}},
                  {.id = "service-ledge",
                   .from = "canal.towpath",
                   .to = "canal.panel",
                   .bends = {{0.165f, -0.178f}, {0.05f, -0.15f}}},
                  {.id = "mill-bridge",
                   .from = "canal.towpath",
                   .to = "canal.mill",
                   .bends = {{0.325f, -0.18f}, {0.355f, -0.235f}}},
                  {.id = "mill-terrace",
                   .from = "canal.mill",
                   .to = "canal.far-stair",
                   .bends = {{0.29f, -0.37f}, {0.15f, -0.375f}}},
                  {.id = "span-foot",
                   .from = "canal.panel",
                   .to = "canal.span",
                   .opensWith = spanBuiltChange,
                   .bends = {{-0.196f, -0.143f}, {-0.216f, -0.178f}},
                   .isDrawnByPlace = true},
                  {.id = "span-head",
                   .from = "canal.span",
                   .to = "canal.far-stair",
                   .opensWith = spanBuiltChange,
                   .bends = {{-0.13f, -0.278f}, {-0.045f, -0.318f}},
                   .isDrawnByPlace = true},
                  {.id = "under-branch",
                   .from = "canal.span",
                   .to = "canal.underside",
                   .opensWith = spanBuiltChange,
                   .bends = {{-0.21f, -0.3f}}}},
        .changes = {birdFlownChange},
        .river = {{-0.72f, -0.185f},
                  {-0.42f, -0.2f},
                  {-0.12f, -0.225f},
                  {0.1f, -0.245f},
                  {0.205f, -0.232f},
                  {0.255f, -0.165f},
                  {0.305f, -0.1f},
                  {0.4f, -0.105f},
                  {0.5f, -0.145f},
                  {0.7f, -0.15f}},
        .riverWidth = 0.075f};
}

WorldDistrict fieldsDistrict()
{
    return {.places = {{.id = "fields.land",
                        .district = "fields",
                        .scene = "fields",
                        .patches = {""},
                        .map = {MapEmblem::DayAndNight,
                                {0.1f, 0.095f},
                                0.15f,
                                {-0.005f, -0.01f}}}},
            .paths = {{.id = "field-shed",
                       .from = "canal.mill",
                       .to = "fields.land",
                       .fromAnchor = "exit.fields",
                       .bends = {{0.17f, -0.285f},
                                 {0.085f, -0.21f},
                                 {0.03f, -0.12f},
                                 {0.005f, -0.05f}}}},
            .changes = {streamRisenChange}};
}
} // namespace

const WorldGraph& worldGraph()
{
    static const auto graph = []
    {
        auto result = WorldGraph {};
        result.add(courtDistrict());
        result.add(deskDistrict());
        result.add(canalDistrict());
        result.add(fieldsDistrict());
        return result;
    }();

    return graph;
}
} // namespace MissingFigure
