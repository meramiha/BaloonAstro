#include "raylib.h"
#include <stdio.h>
#include <strings.h>
int main(int argc, const char * argv[]) {
    if (argc < 3) {
        printf("usage: %s <ASSET-FILE> <OUTPUT-FILE>\n", argv[0]);
        return 1;
    }
    const char* asset_file_name = argv[1];
    const char* output_file_name = argv[2];
     
    size_t asset_file_name_len = strlen(asset_file_name);
    char file_type = asset_file_name[asset_file_name_len-3];
    printf("ext = %c\n", asset_file_name[asset_file_name_len-3]);
    
    switch(file_type) {
    case 'w': {
        Wave wave = LoadWave(asset_file_name);
        WaveFormat(&wave, 44100, 16, wave.channels);
        if(!ExportWaveAsCode(wave, output_file_name)) {
            return 1;
        }
    } break;
    case 'p': {
        Image image = LoadImage(asset_file_name);

        if(!ExportImageAsCode(image, output_file_name)) {
            return 1;
        } 

    } break;
     
    }
    return 0;
}
