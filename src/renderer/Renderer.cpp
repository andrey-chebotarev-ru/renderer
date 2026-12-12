#include "Renderer.h"

#include "common/Timer.h"

#include "BSP.h"
#include "PVS.h"

void Renderer::prepare(const Map& inMap, const IndicesList& remap)
{
    renderEntities.clear();
    translucentEntities.clear();

    map = inMap;

    Debug::printf("Caching surfaces...");

    for (auto& face : map.tree.faces) {
        face.face.texIdx = remap[face.face.texIdx];

        const Texture& tex = textureManager.get(face.face.texIdx);

        float minU = face.face.poly.verts[0].uv.x;
        float minV = face.face.poly.verts[0].uv.y;

        for (const auto& vert : face.face.poly.verts) {
            minU = std::min(minU, vert.uv.x);
            minU = std::min(minV, vert.uv.y);
        }

        float offsetU = -std::floor(minU / tex.getWidth()) * tex.getWidth();
        float offsetV = -std::floor(minV / tex.getHeight()) * tex.getHeight();

        for (auto& vert : face.face.poly.verts) {
            vert.uv.x += offsetU;
            vert.uv.y += offsetV;
        }
    }


    for (auto& face : map.tree.faces) {
        const Texture& tex = textureManager.get(face.face.texIdx);
        face.face.surfIdx = surfaceCache.cache(face.face, tex, 1.0f);
    }



    for (auto& ent : map.entities) {

        if (ent.getClassname() == "worldspawn" || ent.getClassname().starts_with("func_")) {

            if (!ent.faces.size()) {
                continue;
            }

            RenderEntity renderEntity;
            Bounds::AABB3 aabb = Bounds::create(ent.faces);

            BSP::findTouchedLeaves(map.tree, map.tree.rootNodeIdx, aabb, renderEntity.touchedLeaves);

            std::string renderamt = ent.getProperty("renderamt");
            int renderamtVal = 255;

            bool translucent = false;

            if (renderamt != "" && renderamt != "0") {
                renderamtVal = atoi(renderamt.c_str());

                if (renderamtVal != 255) {

                    translucent = true;
                    renderEntity.alpha = ((renderamtVal + 4) >> 3);
                }
            }

            for (auto& face : ent.faces) {
                face.texIdx = remap[face.texIdx];
                const Texture& tex = textureManager.get(face.texIdx);
                face.surfIdx = surfaceCache.cache(face, tex, renderEntity.alpha);
                renderEntity.faces.push_back(face);
            }

            renderEntity.aabb = Bounds::create(renderEntity.faces);

            if (translucent) {
                translucentEntities.push_back(renderEntity);
            }
            else {
                renderEntities.push_back(renderEntity);
            }

            
        }
    }

    renderFaces.reserve(map.tree.getFaceCount());
}

bool Renderer::checkEntityVisibility(const RenderEntity& ent, const Camera& cam, const BoolList& pvsRow)
{
    if (cam.aabbInFrustrum(ent.aabb)) {
        for (auto leafIdx : ent.touchedLeaves) {
            if (pvsRow[leafIdx]) {
                return true;
            }
        }
    }

    return false;
}

void Renderer::drawFaces(const FacePtrList& faces, const Camera& cam, bool fill, RenderStat& stat, bool useSpanBuffer)
{
    for (const auto& face : faces) {

        if (face->type == FaceType::Bounds) {
            continue;
        }

        if (useSpanBuffer && rasterizer.worldIsRasterized()) {
            break;
        }

        uint8_t mipLevel = 0;

        if (face->type == FaceType::Debug)
        {
            Color fillColor = face->debugColor;

            Poly2D renderPoly;

            if (!prepareForRendering(renderPoly, face->poly, cam, mipLevel, false)) {
                continue;
            }

            // Drawing
            stat.trisCount += rasterizer.drawColoredPolygon<false>(renderPoly, fillColor);
            drawWireframe(renderPoly, Color(0, 0, 0));
        }
        else
        {
            const CachedSurface& surf = surfaceCache.get(face->surfIdx);
            Color fillColor = face->debugColor;

            bool notWater = (face->type != FaceType::Liquid);

            Poly2D renderPoly;
            if (!prepareForRendering(renderPoly, face->poly, cam, mipLevel, notWater)) {
                continue;
            }

            // Drawing
            if (fill) {
                stat.trisCount += rasterizer.drawColoredPolygon<false>(renderPoly, fillColor);
                drawWireframe(renderPoly, Color(0, 0, 0));
            }
            else {
                stat.polyCount += rasterizer.drawPolygon<RasterMode::World, false>(renderPoly, surf, mipLevel, stat.clippedSpanCount, useSpanBuffer);
            }
        }

    }
}

void Renderer::drawEntities(const RenderEntityList& ents, const Camera& cam, const BoolList& pvsRow, RenderStat& stat)
{
    for (const auto &ent : ents) {

        if (!checkEntityVisibility(ent, cam, pvsRow)) {
            continue;
        }

        for (const auto& face : ent.faces) {

            uint8_t mipLevel = 0;

            const CachedSurface& surf = surfaceCache.get(face.surfIdx);
            Color fillColor = face.debugColor;

            Poly2D renderPoly;
            if (!prepareForRendering(renderPoly, face.poly, cam, mipLevel, true)) {
                continue;
            }

            // Drawing
            if (surf.translucent) {
                stat.polyCount += rasterizer.drawPolygon<RasterMode::Translucent, true>(renderPoly, surf, mipLevel, stat.clippedSpanCount, false);
            }
            else if (surf.masked) {
                stat.polyCount += rasterizer.drawPolygon<RasterMode::Masked, false>(renderPoly, surf, mipLevel, stat.clippedSpanCount, false);
            }
            else {
                stat.polyCount += rasterizer.drawPolygon<RasterMode::Opaque, false>(renderPoly, surf, mipLevel, stat.clippedSpanCount, false);
            }
            
            stat.entCount++;
        }
    }
}

RenderStat Renderer::drawScene(const Camera& cam, const RenderOptions& opts, InstructionSet iset)
{
    static const BoolList* pvsRow = nullptr;

    RenderStat stat;

    Timer timer;

    renderFaces.clear();
    rasterizer.clearBuffers();

    stat.clearTime = timer.lap();

   currentLeafIdx = BSP::getLeafIdx(map.tree, cam.position);

    if (opts.updatePVS) {
        pvsRow = &map.pvsTable[currentLeafIdx];
    }

    BSP::render(map.tree, cam, renderFaces, *pvsRow, !opts.useSpanBuffer);

    stat.bspTime = timer.lap();

    drawFaces(renderFaces, cam, !opts.renderTextures, stat, opts.useSpanBuffer);

    if (opts.renderPortals) {
        drawPortals(cam, stat);
    }

    if (opts.renderEnts) {
        drawEntities(renderEntities, cam, *pvsRow, stat);
        drawEntities(translucentEntities, cam, *pvsRow, stat);
    }

    stat.spanTime = timer.lap();

    if (iset == InstructionSet::Scalar) {
        stat.spanCount = rasterizer.rasterize<InstructionSet::Scalar>();
    }
    else if (iset == InstructionSet::SSE41) {
        stat.spanCount = rasterizer.rasterize<InstructionSet::SSE41>();
    }
    else {
        stat.spanCount = rasterizer.rasterize<InstructionSet::AVX2>();
    }

    stat.rasterTime = timer.lap();

    stat.occupiedRowCount = rasterizer.occupiedRowCount();

    return stat;
}

void Renderer::drawPortals(const Camera& cam, RenderStat& stat)
{
    const BSP::Leaf& leaf = map.tree.getLeaf(currentLeafIdx);

    FaceList faces;

    for (int portalIdx : leaf.portalIdxs) {
        const BSP::Portal& portal = map.tree.getPortal(portalIdx);

        faces.push_back(Face(portal.poly, -1, FaceType::Debug, Color::getDebugColor(currentLeafIdx + portal.frontLeafIdx)));
    }

   // drawFaces(faces, cam, true, stat);
}

void Renderer::drawPortalLabels(const Camera& cam)
{
    const BSP::Leaf& leaf = map.tree.getLeaf(currentLeafIdx);

    LabelList portalLabels;
    static char buf[256];

    for (int portalIdx : leaf.portalIdxs) {
        const BSP::Portal& portal = map.tree.getPortal(portalIdx);

        sprintf_s(buf, "#%i %i <=> %i", portalIdx, currentLeafIdx, portal.frontLeafIdx);
        portalLabels.push_back(Label(portal.poly.getCenter(), Color::getDebugColor(currentLeafIdx - portal.frontLeafIdx), buf));
    }

    drawLabels(portalLabels, cam);
}

void Renderer::drawText(const std::string& text, int x, int y, color_t color, const Font& font)
{
    char* ptr = const_cast<char*>(text.data());

    int offsetX = x;
    int offsetY = y;

    ColorLUT lut = Color::generateLut(color);

    for (int i = 0; i < text.length(); i++) {

        char c = *ptr;

        if (c == '\n') {
            offsetY += font.charHeight;
            offsetX = x;
            ptr++;
            continue;
        }

        rasterizer.drawChar(c, offsetX, offsetY, lut, font);

        offsetX += font.chars[c].width;

        ptr++;
    }
}