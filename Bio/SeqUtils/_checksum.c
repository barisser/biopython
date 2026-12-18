/* Copyright 2002 by Yves Bastide and Brad Chapman.
 * Copyright 2007 by Sebastian Bassi.
 * All rights reserved.
 *
 * This file is part of the Biopython distribution and governed by your
 * choice of the "Biopython License Agreement" or the "BSD 3-Clause License".
 * Please see the LICENSE file that should have been included as part of this
 * package.
 */

#define PY_SSIZE_T_CLEAN
#include <Python.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

/* Precomputed high 32 bits of the CRC-64-ISO lookup table (poly 0xD8000000). */
static const uint32_t CRC64_TABLE_H[256] = {
    0x00000000U, 0x01B00000U, 0x03600000U, 0x02D00000U,
    0x06C00000U, 0x07700000U, 0x05A00000U, 0x04100000U,
    0x0D800000U, 0x0C300000U, 0x0EE00000U, 0x0F500000U,
    0x0B400000U, 0x0AF00000U, 0x08200000U, 0x09900000U,
    0x1B000000U, 0x1AB00000U, 0x18600000U, 0x19D00000U,
    0x1DC00000U, 0x1C700000U, 0x1EA00000U, 0x1F100000U,
    0x16800000U, 0x17300000U, 0x15E00000U, 0x14500000U,
    0x10400000U, 0x11F00000U, 0x13200000U, 0x12900000U,
    0x36000000U, 0x37B00000U, 0x35600000U, 0x34D00000U,
    0x30C00000U, 0x31700000U, 0x33A00000U, 0x32100000U,
    0x3B800000U, 0x3A300000U, 0x38E00000U, 0x39500000U,
    0x3D400000U, 0x3CF00000U, 0x3E200000U, 0x3F900000U,
    0x2D000000U, 0x2CB00000U, 0x2E600000U, 0x2FD00000U,
    0x2BC00000U, 0x2A700000U, 0x28A00000U, 0x29100000U,
    0x20800000U, 0x21300000U, 0x23E00000U, 0x22500000U,
    0x26400000U, 0x27F00000U, 0x25200000U, 0x24900000U,
    0x6C000000U, 0x6DB00000U, 0x6F600000U, 0x6ED00000U,
    0x6AC00000U, 0x6B700000U, 0x69A00000U, 0x68100000U,
    0x61800000U, 0x60300000U, 0x62E00000U, 0x63500000U,
    0x67400000U, 0x66F00000U, 0x64200000U, 0x65900000U,
    0x77000000U, 0x76B00000U, 0x74600000U, 0x75D00000U,
    0x71C00000U, 0x70700000U, 0x72A00000U, 0x73100000U,
    0x7A800000U, 0x7B300000U, 0x79E00000U, 0x78500000U,
    0x7C400000U, 0x7DF00000U, 0x7F200000U, 0x7E900000U,
    0x5A000000U, 0x5BB00000U, 0x59600000U, 0x58D00000U,
    0x5CC00000U, 0x5D700000U, 0x5FA00000U, 0x5E100000U,
    0x57800000U, 0x56300000U, 0x54E00000U, 0x55500000U,
    0x51400000U, 0x50F00000U, 0x52200000U, 0x53900000U,
    0x41000000U, 0x40B00000U, 0x42600000U, 0x43D00000U,
    0x47C00000U, 0x46700000U, 0x44A00000U, 0x45100000U,
    0x4C800000U, 0x4D300000U, 0x4FE00000U, 0x4E500000U,
    0x4A400000U, 0x4BF00000U, 0x49200000U, 0x48900000U,
    0xD8000000U, 0xD9B00000U, 0xDB600000U, 0xDAD00000U,
    0xDEC00000U, 0xDF700000U, 0xDDA00000U, 0xDC100000U,
    0xD5800000U, 0xD4300000U, 0xD6E00000U, 0xD7500000U,
    0xD3400000U, 0xD2F00000U, 0xD0200000U, 0xD1900000U,
    0xC3000000U, 0xC2B00000U, 0xC0600000U, 0xC1D00000U,
    0xC5C00000U, 0xC4700000U, 0xC6A00000U, 0xC7100000U,
    0xCE800000U, 0xCF300000U, 0xCDE00000U, 0xCC500000U,
    0xC8400000U, 0xC9F00000U, 0xCB200000U, 0xCA900000U,
    0xEE000000U, 0xEFB00000U, 0xED600000U, 0xECD00000U,
    0xE8C00000U, 0xE9700000U, 0xEBA00000U, 0xEA100000U,
    0xE3800000U, 0xE2300000U, 0xE0E00000U, 0xE1500000U,
    0xE5400000U, 0xE4F00000U, 0xE6200000U, 0xE7900000U,
    0xF5000000U, 0xF4B00000U, 0xF6600000U, 0xF7D00000U,
    0xF3C00000U, 0xF2700000U, 0xF0A00000U, 0xF1100000U,
    0xF8800000U, 0xF9300000U, 0xFBE00000U, 0xFA500000U,
    0xFE400000U, 0xFFF00000U, 0xFD200000U, 0xFC900000U,
    0xB4000000U, 0xB5B00000U, 0xB7600000U, 0xB6D00000U,
    0xB2C00000U, 0xB3700000U, 0xB1A00000U, 0xB0100000U,
    0xB9800000U, 0xB8300000U, 0xBAE00000U, 0xBB500000U,
    0xBF400000U, 0xBEF00000U, 0xBC200000U, 0xBD900000U,
    0xAF000000U, 0xAEB00000U, 0xAC600000U, 0xADD00000U,
    0xA9C00000U, 0xA8700000U, 0xAAA00000U, 0xAB100000U,
    0xA2800000U, 0xA3300000U, 0xA1E00000U, 0xA0500000U,
    0xA4400000U, 0xA5F00000U, 0xA7200000U, 0xA6900000U,
    0x82000000U, 0x83B00000U, 0x81600000U, 0x80D00000U,
    0x84C00000U, 0x85700000U, 0x87A00000U, 0x86100000U,
    0x8F800000U, 0x8E300000U, 0x8CE00000U, 0x8D500000U,
    0x89400000U, 0x88F00000U, 0x8A200000U, 0x8B900000U,
    0x99000000U, 0x98B00000U, 0x9A600000U, 0x9BD00000U,
    0x9FC00000U, 0x9E700000U, 0x9CA00000U, 0x9D100000U,
    0x94800000U, 0x95300000U, 0x97E00000U, 0x96500000U,
    0x92400000U, 0x93F00000U, 0x91200000U, 0x90900000U,
};

static int
extract_1byte_view(PyObject *obj, int ascii_only,
                   const unsigned char **out_data, Py_ssize_t *out_len)
{
    if (PyUnicode_CheckExact(obj)) {
        if (ascii_only ? !PyUnicode_IS_ASCII(obj)
                       : PyUnicode_KIND(obj) != PyUnicode_1BYTE_KIND) {
            return 0;
        }
        *out_data = (const unsigned char *)PyUnicode_1BYTE_DATA(obj);
        *out_len = PyUnicode_GET_LENGTH(obj);
        return 1;
    }
    if (PyBytes_CheckExact(obj)) {
        *out_data = (const unsigned char *)PyBytes_AS_STRING(obj);
        *out_len = PyBytes_GET_SIZE(obj);
        return 1;
    }
    if (PyByteArray_CheckExact(obj)) {
        *out_data = (const unsigned char *)PyByteArray_AS_STRING(obj);
        *out_len = PyByteArray_GET_SIZE(obj);
        return 1;
    }
    return 0;
}

static PyObject *
checksum_crc64(PyObject *Py_UNUSED(self), PyObject *obj)
{
    const unsigned char *data = NULL;
    Py_ssize_t len = 0;
    uint64_t crc = 0;
    Py_ssize_t i;
    char buf[24];
    int n;

    if (!extract_1byte_view(obj, 0, &data, &len)) {
        Py_RETURN_NOTIMPLEMENTED;
    }

    for (i = 0; i < len; i++) {
        crc = (crc >> 8) ^ ((uint64_t)CRC64_TABLE_H[(crc ^ data[i]) & 0xFFU] << 32);
    }

    n = snprintf(buf, sizeof(buf), "CRC-%016" PRIX64, crc);
    if (n != 20) {
        PyErr_SetString(PyExc_RuntimeError, "failed to format CRC-64 checksum");
        return NULL;
    }
    return PyUnicode_FromStringAndSize(buf, n);
}

static PyObject *
checksum_gcg(PyObject *Py_UNUSED(self), PyObject *obj)
{
    const unsigned char *data = NULL;
    Py_ssize_t len = 0;
    uint32_t checksum = 0;
    unsigned char high_bits = 0;
    Py_ssize_t i = 0;
    uint32_t j;

    if (!extract_1byte_view(obj, 1, &data, &len)) {
        Py_RETURN_NOTIMPLEMENTED;
    }

    /* Process 57-byte blocks without inner-loop branches (auto-vectorizable). */
    while (i + 57 <= len) {
        uint32_t block_sum = 0;
        for (j = 0; j < 57U; j++) {
            unsigned char c = data[i + (Py_ssize_t)j];
            high_bits |= c;
            if (c >= (unsigned char)'a' && c <= (unsigned char)'z') {
                c = (unsigned char)(c - 32U);
            }
            block_sum += (j + 1U) * (uint32_t)c;
        }
        checksum = (checksum + block_sum) % 10000U;
        i += 57;
    }

    for (j = 0; i < len; i++, j++) {
        unsigned char c = data[i];
        high_bits |= c;
        if (c >= (unsigned char)'a' && c <= (unsigned char)'z') {
            c = (unsigned char)(c - 32U);
        }
        checksum += (j + 1U) * (uint32_t)c;
    }

    /* Fall back to Python if a bytes/bytearray buffer contained non-ASCII bytes. */
    if (high_bits & 0x80U) {
        Py_RETURN_NOTIMPLEMENTED;
    }

    return PyLong_FromUnsignedLong((unsigned long)(checksum % 10000U));
}

static PyMethodDef checksum_methods[] = {
    {"crc64", checksum_crc64, METH_O,
     "Compute CRC-64-ISO checksum for a 1-byte str, bytes, or bytearray."},
    {"gcg", checksum_gcg, METH_O,
     "Compute GCG checksum for an ASCII str, bytes, or bytearray."},
    {NULL, NULL, 0, NULL}
};

static struct PyModuleDef moduledef = {
    PyModuleDef_HEAD_INIT,
    "_checksum",
    "C accelerator for Bio.SeqUtils.CheckSum",
    -1,
    checksum_methods,
    NULL,
    NULL,
    NULL,
    NULL
};

PyMODINIT_FUNC
PyInit__checksum(void)
{
    return PyModule_Create(&moduledef);
}
