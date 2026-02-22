#undef UNICODE
#include "cstdio"
#include "algorithm"

#define array_size(arr) (sizeof(arr)/sizeof(arr[0]))

#pragma GCC diagnostic ignored "-Wc++11-narrowing"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#define STB_IMAGE_RESIZE_IMPLEMENTATION
#include "stb_image_resize2.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

const char *help_text = R"(
Convert image files to ICO.

Syntax: 
      iconvert file(s)...
)";

#define MAX_PATH 256

const int sizes[] = {256}; 

// according to wikipedia article

#pragma pack(push, 1)
struct ICONDIRENTRY {
    char bWidth;
    char bHeight;
    char bColorCount;
    char bReserved;
    short wPlanes;  
    short wBitCount;
    int dwBytesInRes;
    int dwImageOffset;
};

struct ICONDIR {
    short idReserverd;
    short idType;
    short idCount;
    ICONDIRENTRY idEntries[array_size(sizes)];
};
#pragma pack(pop)

struct WriteContext {
    FILE *file;
    int size;
};

void change_ext(const char *filename, const char *ext, char *out) {
    int n = strlen(filename);
    int i = 0;
    for (;i<n; i++) {
        out[i] = filename[i];
        if (filename[i] == '.') break;
    }
    strcpy(out+i, ext);
}

void png_write(void *context_void, void *data, int size) {
    WriteContext *context = (WriteContext *) context_void;
    fwrite(data, 1, size, context->file);
    context->size += size;
}

bool convert_file(const char *filename) {
    if (strlen(filename) > MAX_PATH) {
        printf("ERROR: File path is too long \"%s\".\n", filename);
        return false;
    }
    int w, h, in_channels;
    const int channels = 4;
    unsigned char *data = stbi_load(filename, &w, &h, &in_channels, channels);

    if (!data) {
        printf("ERROR: Failed to load file \"%s\".\n", filename);
        return false;
    }

    ICONDIR ico = {
        .idType = 1,
        .idCount = array_size(sizes),
    };
    
    char out_filename[MAX_PATH+1];
    change_ext(filename, ".ico", out_filename);
    FILE *file = fopen(out_filename, "wb");
    if (file == NULL) {
        printf("ERROR: Failed to create ico file \"%s\".\n", filename);
        return false;
    }
    fwrite(&ico, sizeof(ico), 1, file);

    for (int i=0; i<array_size(sizes); i++) {
        int out_w, out_h;
        if (w > h) {
            out_w = sizes[i];
            out_h = round((out_w / (float)w) * h);
        } else {
            out_h = sizes[i];
            out_w = round((out_h / (float)h) * w);
        }
        unsigned char *resized = stbir_resize_uint8_srgb(data, w, h, 0, 
            NULL, out_w, out_h, 0, (stbir_pixel_layout)channels);
        WriteContext context = {
            .file = file,
            .size = 0
        };
        int success = stbi_write_png_to_func(png_write, &context, out_w, out_h, channels, resized, 0);
        free(resized);
        if (!success) {
            printf("ERROR: Failed to convert sub-image to png in \"%s\".\n", filename);
            fclose(file);
            remove(out_filename);
            return false;
        }
        
        ico.idEntries[i].bWidth = out_w;
        ico.idEntries[i].bHeight= out_h;
        ico.idEntries[i].dwBytesInRes = context.size;
        ico.idEntries[i].wPlanes = 1;
        ico.idEntries[i].wBitCount = 8 * channels;
        ico.idEntries[i].dwImageOffset = ftell(file) - context.size;
    }
    fseek(file, 0, SEEK_SET);
    fwrite(&ico, sizeof(ico), 1, file);
    fclose(file);
    stbi_image_free(data);
    printf("SUCCESS: Created file \"%s\".\n", out_filename);
    return true;
}

int main(int argc, char **argv) {
    if (argc <= 1) {
        printf("%s \n", help_text);
        return -1;
    }
    bool failed = false;
    for (int i=1; i<argc; i++) {
        failed = failed || !convert_file(argv[i]);
    }
    
    return (failed) ? -2 : 0;
}