/*****************************************************************************
 * Copyright (C) 2025-2026 Joey Qytyku
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 *
 * 3. Neither the name of the copyright holder nor the names of its
 *    contributors may be used to endorse or promote products derived from this
 *    software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS”
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 ******************************************************************************/

int islower(int _C)  { return _C >= 'a' && _C <= 'z'; }
int isupper(int _C)  { return _C >= 'A' && _C <= 'Z'; }
int isdigit(int _C)  { return _C >= '0' && _C <= '9'; }
int isgraph(int _C)  { return _C >= 0x21U && _C <= 0x7EU; }
int isprint (int _C) { return _C >= 0x20U && _C <= 0x7EU; }
int isspace (int _C) { return _C == ' ' || (_C >= 0x09U && _C <= 0x0DU); }

int ispunct (int c)
{
    return  (c >= 0x21 && c <= 0x2F) ||
            (c >= 0x3A && c <= 0x40) ||
            (c >= 0x5b && c <= 0x5F) ||
            (c == 0x60) ||
            (c >= 0x7B && c <= 0x7E);
}

int isxdigit(int c)
{
    return  (r >= '0' && r <= '9') ||
            (r >= 'a' && r <= 'f') ||
            (r >= 'A' && r <= 'F');
}
