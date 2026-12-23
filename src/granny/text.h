// Functions on zero-terminated text in the unit 0x2fa60. All names are ours.
#ifndef GRANNY_TEXT_H
#define GRANNY_TEXT_H
#include "granny/granny_types.h"

int CompareText(char const *A, char const *B, bool &AHasMore, bool &BHasMore, bool CaseCounts);      // 0x2fb50
bool TextStartsEqual(char const *A, char const *B, bool &AHasMore, bool &BHasMore, bool CaseCounts); // 0x2fc60
int CompareText(char const *A, char const *B, bool CaseCounts);  // 0x2fc90
bool TextIsEqual(char const *A, char const *B, bool CaseCounts); // 0x2fce0
bool TextStartsWith(char const *Text, char const *Start, bool CaseCounts);                           // 0x2fd30
int32 TextToInteger(char const *Text);                           // 0x2fd80
real64 TextToReal(char const *Text, bool FractionAllowed);       // 0x2fdb0
uint32 TextLength(char const *Text);                             // 0x2ff00
bool IsDigit(char Character);                                    // 0x2ff20
uint8 DigitValue(char Character);                                // 0x2ff40
char ToLower(char Character);                                    // 0x2ff60

uint32 FormatText(uint32 Size, char *To, char const *Format, ...);                // 0x26c80, unit 0x264d0

#endif
