#define TAGLIB_STATIC

#include "raylib.h"
#include "taglib/fileref.h"
#include "taglib/taglib/flac/flacfile.h"
#include "taglib/tag.h"

Image load_cover(const char * filePath)
{
    TagLib::FileRef f(filePath);

    if (!f.isNull()) {
        TagLib::List<TagLib::VariantMap> complexPics = f.file()->complexProperties("PICTURE");
        if (!complexPics.isEmpty()) {
            TagLib::VariantMap picMap = complexPics.front();

            TagLib::ByteVector imgData = picMap["data"].toByteVector();
            TagLib::String mimeType = picMap["mimeType"].toString();

            if (!imgData.isEmpty()) {
                const char* fileTypeHint = ".jpg";
                if (mimeType == "image/png") {
                    fileTypeHint = ".png";
                }

                Image img = LoadImageFromMemory(
                    fileTypeHint, 
                    reinterpret_cast<const unsigned char*>(imgData.data()), 
                    imgData.size()
                );

                return img;
            }
        }
    }

    TraceLog(LOG_INFO, "TAGLIB: Can't load audio cover from metadata");
    return GenImageColor(1, 1, CLITERAL(Color){ 32, 32, 32, 0 });
}