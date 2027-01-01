#ifndef MAP_POLLUTION_POS_HPP
#define MAP_POLLUTION_POS_HPP

#include <dolphin/types.h>

class TPollutionLayer;

/**
 * @brief Describes how a pollution texture is positioned in a layer.
 * @details Contains the information required for mapping from a layer's
 * object-space coordinates to texture coordinate space of the pollution
 * texture, as well as a heightmap for the region of the world covered by the
 * layer.
 */
class TPollutionPos {
public:
	TPollutionPos();
	void init(TPollutionLayer* owner, f32 vertical_offset, f32 texel_size,
	          u8* depth_map, int log2_width, int log2_height);
	int worldToTexSize(f32) const;
	int worldToDepth(f32) const;
	bool isProhibit(int, int) const;
	void subtractFromYMap(int, int, f32) const;
	bool isSame(int, int, f32) const;
	f32 getDepthWorld(int, int) const;
	int getEdgeDegree(int, int) const;

	// fabricated
	u32 index(int x, int z) const
	{
		// 8-bit texture, stored as 8x4 texel blocks of 0x20 bytes each
		int blockX         = x >> 3;
		int blockZ         = z >> 2;
		int log2BlocksWide = mLog2Width - 3;
		return (z & 3U) * 8 + (blockX + (blockZ << log2BlocksWide)) * 0x20
		       + (x & 7U);
	}
	int getDepth(int x, int z) const { return mHeightMap[index(x, z)]; }
	void setDepth(int x, int z, int v) const { mHeightMap[index(x, z)] = v; }

	bool isInArea(int x, int z) const
	{
		if (x < 0 || getWidth() <= x || z < 0 || getHeight() <= z)
			return false;
		return true;
	}

	int getWidth() const { return mWidth; }
	int getHeight() const { return mHeight; }
	f32 getTexelSize() const { return mTexelSize; }
	f32 texToWorldSize(int v) const { return v * mTexelSize; }
	f32 depthToWorld(int v) const
	{
		f32 f = v * mTexelSize;
		return mVerticalOffset + f;
	}

public:
	/* 0x0 */ int mWidth;
	/* 0x4 */ int mHeight;
	/* 0x8 */ int mLog2Width;
	/* 0xC */ int mLog2Height;
	/* 0x10 */ f32 mVerticalOffset;
	/* 0x14 */ f32 mTexelSize;
	/* 0x18 */ f32 mInverseTexelScale;
	/* 0x1C */ u8* mHeightMap;
	/* 0x20 */ TPollutionLayer* mOwner;
};

#endif
