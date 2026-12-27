/*
 * Copyright (c) 2020 Raspberry Pi (Trading) Ltd.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef _ELF2UF2_H
#define _ELF2UF2_H


#include <cstdio>
#include <fstream>

#include "boot/uf2.h"

#include "elf_file.h"
#include "model.h"

// we require 256 (as this is the page size supported by the device)
#define LOG2_PAGE_SIZE 8u
#define UF2_PAGE_SIZE (1u << LOG2_PAGE_SIZE)

void uf2_he(uf2_block &block);
void uf2_le(uf2_block &block);

// Blocks are little-endian in a file, and in the host's order here. Check the stream for failure after each
void read_uf2_block(std::istream &in, uf2_block &block);
void write_uf2_block(std::ostream &out, uf2_block block);


uf2_block gen_abs_block(uint32_t abs_block_loc);
bool check_abs_block(uf2_block block);
int bin2uf2(std::shared_ptr<std::iostream> in, std::shared_ptr<std::iostream> out, uint32_t address, uint32_t family_id, model_t model, uint32_t abs_block_loc=0, bool verbose=false);
int elf2uf2(std::shared_ptr<std::iostream> in, std::shared_ptr<std::iostream> out, uint32_t family_id, model_t model, uint32_t package_addr=0, uint32_t abs_block_loc=0, bool verbose=false);


#endif