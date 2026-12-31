#ifndef BGDP_H
#define BGDP_H

#include <stdint.h>
#include <stdio.h>

uint64_t read_le(const unsigned char *raw, size_t size);
int read_at(FILE *fp, long offset, unsigned char *buffer, size_t size);
int contains_marker(FILE *fp, long limit, const char *marker);

void print_dcb_headers(void);
void print_dcb_stub_headers(void);
int print_dcb_file(const unsigned char *header, const unsigned char *raw, size_t size);
int print_dcb_embedded(FILE *fp, long size);

void print_div_headers(void);
int print_div(FILE *fp, long size, const char *filename);

void print_gemix_headers(void);
int print_gemix(FILE *fp, long size);

void print_divgo_headers(void);
int print_divgo(FILE *fp, long size);

int disasm_file(FILE *fp, const char *filename, int dump);

#endif
