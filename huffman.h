#include <malloc.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

/*
FORMAT OF ENCODED DATA
1. 4 bytes to show    number bits were used for encoded message = X
2. 1 byte to show     number of symbols in the alphabet = Y
3. 1 byte to show     the maximum size of symbol code in encoded format
-------------------------REPEAT Y TIMES-------------------------------------
4. 1 byte to show     size of symbol's Huffman code = Z
5. Z bits to show     symbol's Huffman code
6. 1 byte to show	  symbol's ASCII code
----------------------------------------------------------------------------
7. X bits to show the encoded message
8. Garbage data (because number of encoded data not always can be divided by 8)

EXAMPLE
[string]ABCD
[number of symbols in the alphabet]4
[symbols table]  A  11
				 B  10
				 C  01
				 D  00
[encoded string]
00000000 00000000 00000000 00001000 00000100 00000010 00000010 11 01000001 00000010 10 01000010 00000010 01 01000011 00000010 00 01000100 11100100
				 1                 |    2   |    3   |    4   | 5|    6   |    4   |5 |    6   |    4   |5 |   6    |    4   | 5|    6   | 7      |8
(no garbage data in this example)

*/

typedef struct Letter {
	char symbol;
	unsigned long long int hCode;
	unsigned int hCodeLength;
	unsigned int freq;
}letter;

typedef struct Node {
	char symbol;
	unsigned int freq;
	struct Node* left;
	struct Node* right;
}node;

typedef struct DoubleLinkedList {
	node* qNode;
	struct DoubleLinkedList* next;
	struct DoubleLinkedList* prev;
}dList;

char* stringInput(FILE*, unsigned int*, char);
char* stringInputD(FILE*, unsigned int*);
char* stringInputC(FILE*, unsigned int*);
void stringEncode(char*, FILE*, unsigned int);
void stringDecode(char*, FILE*, char*);

char* stringInput(FILE* in, unsigned int* codeSize, char mode) {
	char symbol = getc(in);
	char* res;
	if ((symbol & 255) == 1) {
		res = stringInputD(in, codeSize);
		if (mode == 'c') {
			char* out = (char*)malloc(sizeof(char) * (*codeSize + 1));
			*codeSize += 1;
			out[0] = 1;
			for (int i = 1; i < *codeSize; i++)
				out[i] = res[i - 1];

			return out;
		}

		return res;
	}
	else {
		fseek(in, -1, SEEK_CUR);
		res = stringInputC(in, codeSize);
		//printf("%u", *codeSize);
		return res;
	}

}

char* stringInputD(FILE* in, unsigned int* codeSize) {
	unsigned int messageBitSize,
		stringByteSize,
		letterBitSize,
		numOfLetters,
		maxSymbolCodeLength;
	char symbol;
	char* string;

	messageBitSize = 0;
	numOfLetters = 0;
	maxSymbolCodeLength = 0;

	string = (char*)malloc(sizeof(char) * 6);

	symbol = getc(in);
	messageBitSize += ((symbol & 127) << 21);
	string[0] = symbol;

	symbol = getc(in);
	messageBitSize += (symbol & 127) << 14;
	string[1] = symbol;

	symbol = getc(in);
	messageBitSize += (symbol & 127) << 7;
	string[2] = symbol;

	symbol = getc(in);
	messageBitSize += symbol & 127;
	string[3] = symbol;

	symbol = getc(in);
	numOfLetters += (symbol & 255) + 1;
	string[4] = symbol;

	symbol = getc(in);
	maxSymbolCodeLength += symbol & 255;
	string[5] = symbol;

	stringByteSize = 6 + ceil((float)((16 + maxSymbolCodeLength) * numOfLetters + messageBitSize) / 8);

	string = (char*)realloc(string, sizeof(char) * stringByteSize);

	for (int i = 6; i < stringByteSize; i++) {
		symbol = getc(in);
		string[i] = symbol & 255;
	}

	*codeSize = stringByteSize;
	fclose(in);
	return string;
}

char* stringInputC(FILE* in, unsigned int* size) {
	int   strLength = 0,
		arrCapacity = 1;
	char* string = (char*)malloc(sizeof(char));
	char  symbol = getc(in);

	while (feof(in) == 0) {
		string[strLength++] = symbol;

		if (strLength >= arrCapacity) {
			arrCapacity *= 2;
			string = (char*)realloc(string, arrCapacity * sizeof(char));
		}

		symbol = fgetc(in);
	}
	string[strLength] = '\0';
	*size = strLength;
	return string;
}

void stringEncode(char* string, FILE* out, unsigned int size) {
	node* huffmanTreeCreation(char*, letter**, unsigned int*, unsigned int);
	unsigned long long int getHuffmanCode(char, node*, unsigned long long int, unsigned int*);
	unsigned int getLetterIndex(char, letter*);

	letter* letters;
	node* tree;
	unsigned int numOfLetters,
		maxSymbolCodeLength,
		messageEncodedBitSize,
		messageEncodedByteSize,
		stringEncodedByteSize,
		symbolCodeLength,
		bitPos,
		addBit,
		currentLetterIndex;
	char symbolCode,
		* encodedString;

	letters = NULL;
	tree = huffmanTreeCreation(string, &letters, &numOfLetters, size);

	maxSymbolCodeLength = 0;
	messageEncodedBitSize = 0;
	for (int i = 0; i < numOfLetters; i++) {
		(letters + i)->hCode = getHuffmanCode((letters + i)->symbol, tree, 0, &((letters + i)->hCodeLength));
		if ((letters + i)->hCodeLength > maxSymbolCodeLength)
			maxSymbolCodeLength = (letters + i)->hCodeLength;
		messageEncodedBitSize += (letters + i)->hCodeLength * (letters + i)->freq;
	}

	stringEncodedByteSize = (4 + 1 + 1 + ceil((float)((8 + maxSymbolCodeLength + 8) * numOfLetters + messageEncodedBitSize) / 8));
	encodedString = (char*)malloc(sizeof(char) * stringEncodedByteSize);
	memset(encodedString, 0, stringEncodedByteSize);
	encodedString[0] += (messageEncodedBitSize >> 21) | 128;
	encodedString[1] += (messageEncodedBitSize >> 14) | 128;
	encodedString[2] += (messageEncodedBitSize >> 7) | 128;
	encodedString[3] += messageEncodedBitSize | 128;
	encodedString[4] += (numOfLetters - 1);
	encodedString[5] += maxSymbolCodeLength;

	bitPos = 48;
	for (int i = 0; i < numOfLetters; i++) {
		for (int j = 0; j < 8; j++) {
			addBit = (((letters + i)->hCodeLength) >> 7 - j) & 1;
			encodedString[bitPos / 8] += addBit << 7 - bitPos % 8;
			bitPos++;
		}

		for (int j = 0; j < maxSymbolCodeLength - (letters + i)->hCodeLength; j++) bitPos++;
		for (int j = 0; j < (letters + i)->hCodeLength; j++) {
			addBit = (((letters + i)->hCode) >> (letters + i)->hCodeLength - 1 - j) & 1;
			encodedString[bitPos / 8] += addBit << (7 - bitPos % 8);
			bitPos++;
		}

		for (int j = 0; j < 8; j++) {
			addBit = (((letters + i)->symbol) >> 7 - j) & 1;
			encodedString[bitPos / 8] += addBit << (7 - (bitPos % 8));
			bitPos++;
		}
	}
	for (int i = 0; i < size; i++) {
		currentLetterIndex = getLetterIndex(*(string + i), letters);
		for (int j = 0; j < (letters + currentLetterIndex)->hCodeLength; j++) {
			addBit = (((letters + currentLetterIndex)->hCode) >> (letters + currentLetterIndex)->hCodeLength - 1 - j) & 1;
			encodedString[bitPos / 8] += addBit << (7 - bitPos % 8);
			bitPos++;
		}
	}

	fputc(1, out);
	for (int i = 0; i < stringEncodedByteSize; i++) 
		fputc(encodedString[i] & 255, out);

	free(letters);
	free(encodedString);
	fclose(out);
}

void stringDecode(char* string, FILE* out, char* outPath) {
	char messageDecode(node*, unsigned int*, char*, FILE*);
	unsigned int messageEncodedBitSize,
		stringEncodedByteSize,
		numOfLetters,
		maxSymbolCodeLength,
		bitPos,
		addBit;
	letter* letters;
	node* tree,
		* currentBranch;

	messageEncodedBitSize = ((string[0] & 127) << 21) + ((string[1] & 127) << 14) + ((string[2] & 127) << 7) + (string[3] & 127);
	numOfLetters = (string[4] & 255) + 1;
	maxSymbolCodeLength = string[5] & 255;
	stringEncodedByteSize = (4 + 1 + 1 + ceil((float)((8 + maxSymbolCodeLength + 8) * numOfLetters + messageEncodedBitSize) / 8));

	letters = (letter*)malloc(sizeof(letter) * numOfLetters);
	tree = (node*)malloc(sizeof(node));
	tree->right = NULL;
	tree->left = NULL;

	bitPos = 48;
	for (int i = 0; i < numOfLetters; i++) {
		currentBranch = tree;
		(letters + i)->hCode = 0;
		(letters + i)->symbol = 0;
		(letters + i)->hCodeLength = 0;

		for (int j = 0; j < 8; j++) {
			addBit = ((string[bitPos / 8] & 255) >> 7 - bitPos % 8) & 1;
			(letters + i)->hCodeLength += addBit << 7 - j;
			bitPos++;
		}

		for (int j = 0; j < maxSymbolCodeLength - (letters + i)->hCodeLength; j++) bitPos++;
		for (int j = 0; j < (letters + i)->hCodeLength; j++) {

			addBit = ((string[bitPos / 8] & 255) >> (7 - bitPos % 8)) & 1;

			if (addBit == 1) {
				if (currentBranch->right == NULL) {
					currentBranch->right = (node*)malloc(sizeof(node));
					currentBranch->right->left = NULL;
					currentBranch->right->right = NULL;
				}
				currentBranch = currentBranch->right;
			}
			else {
				if (currentBranch->left == NULL) {
					currentBranch->left = (node*)malloc(sizeof(node));
					currentBranch->left->left = NULL;
					currentBranch->left->right = NULL;
				}
				currentBranch = currentBranch->left;
			}

			(letters + i)->hCode += addBit << (letters + i)->hCodeLength - 1 - j;
			bitPos++;
		}

		for (int j = 0; j < 8; j++) {
			addBit = ((string[bitPos / 8] & 255) >> 7 - bitPos % 8) & 1;
			(letters + i)->symbol += addBit << 7 - j;
			bitPos++;
		}

		currentBranch->symbol = (letters + i)->symbol;

	}

	unsigned int bitPosCopy = bitPos;
	char symbol = messageDecode(tree, &bitPosCopy, string, out);
	if ((symbol & 255) == 1) {
		fclose(out);
		out = fopen(outPath, "wb");
	}

	while (bitPos < messageEncodedBitSize + 48 + (16 + maxSymbolCodeLength) * numOfLetters) {
		symbol = messageDecode(tree, &bitPos, string, out);
		putc(symbol, out);
	}

	free(letters);
}

//stringEncode auxillary functions

node* huffmanTreeCreation(char* string, letter** letters, unsigned int* numOfLetters, unsigned int size) {
	void   addToAlphabet(char, letter**, unsigned int*);
	dList* dListInit();
	void   dListPush(dList*, node*);
	void   dListInsert(dList*, node*);
	void   dListPop(dList*);
	void   dListDelete(dList*);

	node* root;
	dList* priorQueue;
	unsigned int numOfQueueElements,
		elementFreq;

	*numOfLetters = 0;
	for (unsigned int i = 0; i < size; i++)
		addToAlphabet(string[i], letters, numOfLetters);

	priorQueue = dListInit();
	numOfQueueElements = *numOfLetters;
	for (int i = 0; i < numOfQueueElements; i++) {
		node* newNode = (node*)malloc(sizeof(node));
		newNode->left = NULL;
		newNode->right = NULL;
		newNode->freq = (*letters + i)->freq;
		newNode->symbol = (*letters + i)->symbol;

		dListInsert(priorQueue, newNode);
	}

	while (numOfQueueElements != 1) {
		node* left = priorQueue->next->qNode;
		dListPop(priorQueue);
		node* right = priorQueue->next->qNode;
		dListPop(priorQueue);

		elementFreq = left->freq + right->freq;
		node* newNode = (node*)malloc(sizeof(node));
		newNode->left = left;
		newNode->right = right;
		newNode->freq = elementFreq;
		newNode->symbol = '\0';
		dListInsert(priorQueue, newNode);

		numOfQueueElements -= 1;
	}

	root = priorQueue->prev->qNode;
	dListDelete(priorQueue);
	return root;
}

unsigned long long int getHuffmanCode(char symbol, node* tree, unsigned long long int code, unsigned int* length) {
	unsigned long long int leftResult, rightResult;
	unsigned int leftLength = *length + 1,
		rightLength = *length + 1;
	if (tree->left == NULL && tree->right == NULL)
		if (tree->symbol == symbol)
			return code;
		else {
			*length = 0;
			return 0;
		}

	if (tree->left != NULL) leftResult = getHuffmanCode(symbol, tree->left, (code << 1), &(leftLength));
	if (tree->right != NULL) rightResult = getHuffmanCode(symbol, tree->right, (code << 1) + 1, &(rightLength));

	*length = rightLength + leftLength;
	return leftResult | rightResult;
}

unsigned int getLetterIndex(char symbol, letter* letters) {
	int i;
	for (i = 0; (letters + i)->symbol != symbol; i++);
	return i;
}

void addToAlphabet(char symbol, letter** letters, unsigned int* numOfLetters) {

	for (unsigned int i = 0; i < *numOfLetters; i++) {
		if ((*letters)[i].symbol == symbol) {
			(*letters)[i].freq += 1;
			return;
		}
	}

	*numOfLetters += 1;
	*letters = (letter*)realloc(*letters, sizeof(letter) * *numOfLetters);
	(*letters)[*numOfLetters - 1].symbol = symbol;
	(*letters)[*numOfLetters - 1].freq = 1;
	(*letters)[*numOfLetters - 1].hCode = 0;
	(*letters)[*numOfLetters - 1].hCodeLength = 0;

	return;
}

dList* dListInit() {
	dList* newList = (dList*)malloc(sizeof(dList));
	newList->next = NULL;
	newList->prev = NULL;
	newList->qNode = NULL;
}

void dListPush(dList* priorQueue, node* addNode) {
	dList* newNode = (dList*)malloc(sizeof(dList));

	newNode->qNode = addNode;
	newNode->next = NULL;
	newNode->prev = priorQueue->next;

	if (priorQueue->next != NULL)
		priorQueue->next->next = newNode;

	priorQueue->next = newNode;

	if (priorQueue->prev == NULL)
		priorQueue->prev = newNode;
}

void dListInsert(dList* priorQueue, node* addNode) {
	dList* rightNeighbor = priorQueue->prev,
		* leftNeighbor = NULL;

	if (priorQueue->prev == NULL) {
		dListPush(priorQueue, addNode);
		return;
	}

	while (rightNeighbor->next != NULL && rightNeighbor->qNode->freq > addNode->freq) {
		leftNeighbor = rightNeighbor;
		rightNeighbor = rightNeighbor->next;
	}

	//Top right position
	if (rightNeighbor->next == NULL && rightNeighbor->qNode->freq > addNode->freq)
		dListPush(priorQueue, addNode);
	//Top left position
	else if (leftNeighbor == NULL) {
		dList* newNode = (dList*)malloc(sizeof(dList));
		newNode->qNode = addNode;
		newNode->next = rightNeighbor;
		newNode->prev = NULL;
		rightNeighbor->prev = newNode;
		priorQueue->prev = newNode;
	}
	//middle position
	else {
		dList* newNode = (dList*)malloc(sizeof(dList));
		newNode->qNode = addNode;
		newNode->next = rightNeighbor;
		newNode->prev = leftNeighbor;

		leftNeighbor->next = newNode;
		rightNeighbor->prev = newNode;
	}
}

void dListPop(dList* priorQueue) {
	if (priorQueue->prev == NULL) return;
	if (priorQueue->next == priorQueue->prev) {
		free(priorQueue->next);
		priorQueue->next = NULL;
		priorQueue->prev = NULL;
	}
	else {
		priorQueue->next = priorQueue->next->prev;
		free(priorQueue->next->next);
		priorQueue->next->next = NULL;
	}
}

void dListDelete(dList* list) {
	if (list == NULL) return;

	dList* ptr = list->prev;
	while (ptr->next != NULL) {
		list->prev = ptr->next;
		free(ptr);
		ptr = list->prev;
	}
	free(ptr);
	free(list);
}

//stringDecode auxillary functions

char messageDecode(node* root, unsigned int* bitPos, char* string, FILE* out) {
	unsigned int currentBit;
	currentBit = ((string[*bitPos / 8] & 255) >> (7 - (*bitPos) % 8)) & 1;
	if (root->left == NULL && root->right == NULL) 
		return root->symbol;

	if (currentBit == 0) {
		(*bitPos)++;
		messageDecode(root->left, bitPos, string, out);
	}
	else {
		(*bitPos)++;
		messageDecode(root->right, bitPos, string, out);
	}
}