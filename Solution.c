#define _CRT_SECURE_NO_WARNINGS

#include <windows.h>

#include "huffman.h"

int main() {
	SetConsoleCP(1251);
	SetConsoleOutputCP(1251);
	FILE* in,
		* out;
	char task,
		 inputEncoded;
	char *input, *fileIn, *fileOut;
	unsigned int size;

	fileIn = (char*)malloc(sizeof(char) * 32);
	fileOut = (char*)malloc(sizeof(char) * 32);
	scanf("%s %s %c", fileIn, fileOut, &task);

	in = fopen(fileIn, "r");
	inputEncoded = getc(in);
	fclose(in);
	if ((inputEncoded & 255) == 1)
		in = fopen(fileIn, "rb");
	else
		in = fopen(fileIn, "r");

	
	if (task == 'c') {
		out = fopen(fileOut, "wb");
		input = stringInput(in, &size, task);
		stringEncode(input, out, size);
	}
	if (task == 'd') {
		out = fopen(fileOut, "w");
		input = stringInput(in, &size, task);
		stringDecode(input, out, fileOut);
	}

	free(fileIn);
	free(fileOut);

	return 0;
}