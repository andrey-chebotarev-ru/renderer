#pragma once

#include "BaseRenderer.h"

struct RenderOptions
{
	bool renderTextures = true;
	bool renderEnts = true;
	bool renderPortals = false;
	bool updatePVS = true;
	bool useSpanBuffer = true;
};

struct RenderStat
{
	size_t polyCount = 0;
	size_t trisCount = 0;
	size_t entCount = 0;
	size_t spanCount = 0;
	size_t clippedSpanCount = 0;
	size_t occupiedRowCount = 0;

	float clearTime;
	float bspTime;
	float spanTime;
	float rasterTime;
};

class Renderer : public BaseRenderer
{
public:

	Renderer(size_t screenWidth, size_t screenHeight, float fov, float nearPlaneDistance, float farPlaneDistance, const TextureManager& textureManager, SurfaceCache& surfaceCache, const Debug& debug)
		: BaseRenderer(screenWidth, screenHeight, fov, nearPlaneDistance, farPlaneDistance, debug), textureManager(textureManager), surfaceCache(surfaceCache) {	
	}

	void prepare(const Map& inMap, const IndicesList& remap);

	bool checkEntityVisibility(const RenderEntity& ent, const Camera& cam, const BoolList& pvsRow);

	void drawFaces(const FacePtrList& faces, const Camera& cam, bool fill, RenderStat& stat, bool useSpanBuffer);
	void drawEntities(const RenderEntityList& ents, const Camera& cam, const BoolList& pvsRow, RenderStat& stat);

	RenderStat drawScene(const Camera& cam, const RenderOptions& opts, InstructionSet iset);

	void drawPortals(const Camera& cam, RenderStat& stat);
	void drawPortalLabels(const Camera& cam);

	void drawText(const std::string& text, int x, int y, uint16_t color, const Font& font);

	template<typename... Args>
	void printf(int x, int y, uint16_t color, const Font& font, std::format_string<Args...> format, Args&&... args)
	{
		std::string text = std::format(format, std::forward<Args>(args)...);
		
		drawText(text, x, y, color, font);
	}
	
private:

	Map map;

	size_t currentLeafIdx;

	RenderEntityList renderEntities;
	RenderEntityList translucentEntities;
	FacePtrList renderFaces;

	const TextureManager& textureManager;
	SurfaceCache& surfaceCache;


};