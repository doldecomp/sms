#ifndef GC2D_RESOURCE_TEXTURE_HPP
#define GC2D_RESOURCE_TEXTURE_HPP

#include <JSystem/JKernel/JKRFileLoader.hpp>
#include <JSystem/JUtility/JUTTexture.hpp>

// fabricated name
// A texture whose image is looked up by path in the mounted archives.
class TResourceTexture : public JUTTexture {
public:
	explicit TResourceTexture(const char* path)
	    : JUTTexture((const ResTIMG*)JKRGetResource(path))
	{
	}
};

#endif
