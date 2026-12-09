package main

/*
#include "xmip_module.h"
#include <string.h>

XmipStatus xmip_create_module_v1(const XmipHost *host, XmipModule *out);

typedef struct
{
    const uint8_t *bytes;
    size_t len;
    size_t at;
} Source;

// Three bytes at most a read, so validate reads to the end through short reads.
static int64_t read_source(void *ctx, uint8_t *buf, size_t len)
{
    Source *s = ctx;
    size_t left = s->len - s->at;
    size_t n = left < len ? left : len;
    if (n > 3)
    {
        n = 3;
    }
    memcpy(buf, s->bytes + s->at, n);
    s->at += n;
    return (int64_t)n;
}

static XmipStr text(const char *literal)
{
    return (XmipStr){.ptr = (const uint8_t *)literal, .len = strlen(literal)};
}

// The probe in C, driven from Go's test: it exercises the table the way a
// host would. Returns the number of the first check that failed, 0 for none.
static int probe(void)
{
    static const char stream[] = "xmip round-trip";
    XmipModule module = {};
    const XmipHost foreign = {.abi_version = 99u};
    if (xmip_create_module_v1(&foreign, &module) != XMIP_E_UNSUPPORTED) return 1;
    if (module.vtable != NULL) return 2;
    const XmipHost host = {.abi_version = XMIP_ABI_VERSION};
    if (xmip_create_module_v1(&host, &module) != XMIP_OK) return 3;
    XmipStr standard = module.descriptor.standard;
    if (standard.len != 2 || memcmp(standard.ptr, "go", 2) != 0) return 4;
    const XmipContractVtable *table = module.vtable;
    if (table->header.start(module.state) != XMIP_OK) return 5;
    void *contract = NULL;
    if (table->load(module.state, text("any"), &contract) != XMIP_OK || !contract) return 6;
    Source source = {.bytes = (const uint8_t *)stream, .len = sizeof stream - 1};
    const XmipReader reader = {.ctx = &source, .read = read_source};
    const XmipDiagnostic *diagnostics = NULL;
    size_t count = 7;
    XmipStatus judged = table->validate(module.state, contract, &reader, &diagnostics, &count);
    if (judged != XMIP_OK) return 7;
    if (count != 0 || source.at != source.len) return 8;
    XmipStr implied = {};
    XmipStatus said = table->implies(module.state, contract, text("descriptor"), &implied);
    if (said != XMIP_OK || implied.len != 3) return 9;
    XmipStatus none = table->implies(module.state, contract, text("nothing"), &implied);
    if (none != XMIP_E_NOT_FOUND) return 10;
    table->release(module.state, contract);
    if (table->header.stop(module.state) != XMIP_OK) return 11;
    if (module.last_error(module.state).len != 0) return 12;
    module.destroy(module.state);
    return 0;
}
*/
import "C"

// Probe drives the module through the C header's own types and returns the
// number of the first check that failed, or 0.
func Probe() int {
	return int(C.probe())
}
