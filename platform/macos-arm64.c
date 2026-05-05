#include "../store_value.h"
#include "raylib.h"
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>
#include <stdlib.h>
#include <strings.h>

#include <CoreServices/CoreServices.h>


#define APP_NAME "BaloonAstro/"
#define STORAGE_FILE "storage.data"

#define SAVE_SIZE sizeof(uint32_t) 

char save_file_path_resolved[1024];


typedef struct {
	size_t size;
	size_t capacity;
	char* buffer;
} StringBuilder;

void sb_append(StringBuilder *sb, const char *str) {
	size_t len = strlen(str);
	if (sb->size + len >= sb->capacity) {
		if (sb->capacity == 0) {
			sb->capacity = 128;
		}
		sb->capacity *= 2;
		sb->buffer = realloc(sb->buffer, sb->capacity);
	}

	memcpy(sb->buffer + sb->size, str, len);
	sb->size += len;

	sb->buffer[sb->size] = '\0';
}

char* getSaveFilePath() {
	FSRef ref;

	OSType folderType = kApplicationSupportFolderType; // NOLINT
	char path[PATH_MAX];

	FSFindFolder( kUserDomain, folderType, kCreateFolder, &ref );

	FSRefMakePath( &ref, (UInt8*)&path, PATH_MAX );
	
	
	StringBuilder sb = {};
	sb_append(&sb, path);
	sb_append(&sb, "/");
	sb_append(&sb, APP_NAME);
	mkdir(sb.buffer, 0755);
	sb_append(&sb, STORAGE_FILE);
	
	
	printf("save file path = %s\n", sb.buffer);
	

	return sb.buffer;
}

uint32_t readHighScore() {
	uint32_t high_score = 0;
	int data_size = SAVE_SIZE;
	printf("Loading high score...\n");
	unsigned char *data = LoadFileData(getSaveFilePath(), &data_size);
	
	if (data != NULL) {
		high_score = *(uint32_t*)data;
		printf("high_score = %d\n", high_score);
	} else {
		printf("error: data is NULL\n");
	}
	UnloadFileData(data);
	return high_score;
}

void writeHighScore(uint32_t high_score) {
	printf("Saving high score...\n");
	printf("high_score = %d\n", high_score);
	
	char * save_file = getSaveFilePath();
	if (save_file == NULL) {
		printf("error: save_file is NULL\n");
		return;
	}
	if(!SaveFileData(save_file, (void*)&high_score, SAVE_SIZE)) {
		printf("error: SaveFileData failed\n");
	}
	return;
}

