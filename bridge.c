/*
 * The C side of the Go contract: the entrypoint, the contract table and the
 * lifecycle, as the C contract has them, with the judgement delegated to Go
 * through the cgo export xmipGoJudge. cgo compiles this file into the shared
 * library beside the Go code, as C23 (contract.go's #cgo CFLAGS).
 */

#include "xmip_module.h"

#include "_cgo_export.h"

#include <stdlib.h>
#include <string.h>

#define XMIP_GO_MESSAGE_MAX 256

typedef struct
{
    char *descriptor;
    size_t descriptor_len;
} Contract;

typedef struct
{
    XmipDiagnostic diagnostic;
    char message[XMIP_GO_MESSAGE_MAX];
    char error[XMIP_GO_MESSAGE_MAX];
} State;

static XmipStr str_of(const char *text, size_t len)
{
    return (XmipStr){.ptr = (const uint8_t *)text, .len = len};
}

/* A borrowed XmipStr over a null-terminated string. */
static XmipStr literal(const char *text)
{
    return str_of(text, strlen(text));
}

static XmipStatus configure([[maybe_unused]] void *state, [[maybe_unused]] XmipStr toml)
{
    return XMIP_OK;
}

static XmipStatus start([[maybe_unused]] void *state)
{
    return XMIP_OK;
}

static XmipStatus stop([[maybe_unused]] void *state)
{
    return XMIP_OK;
}

static XmipStatus load([[maybe_unused]] void *state, XmipStr descriptor, void **out_contract)
{
    if (out_contract == NULL)
    {
        return XMIP_E_INVALID;
    }
    Contract *contract = calloc(1, sizeof *contract);
    if (contract == NULL)
    {
        return XMIP_E_CAPACITY;
    }
    if (descriptor.len > 0)
    {
        contract->descriptor = malloc(descriptor.len);
        if (contract->descriptor == NULL)
        {
            free(contract);
            return XMIP_E_CAPACITY;
        }
        memcpy(contract->descriptor, descriptor.ptr, descriptor.len);
        contract->descriptor_len = descriptor.len;
    }
    *out_contract = contract;
    return XMIP_OK;
}

static void release([[maybe_unused]] void *state, void *contract)
{
    Contract *c = contract;
    if (c == NULL)
    {
        return;
    }
    free(c->descriptor);
    free(c);
}

static XmipStatus validate(void *state, void *contract, const XmipReader *in,
                           const XmipDiagnostic **out, size_t *out_len)
{
    State *s = state;
    Contract *c = contract;
    if (s == NULL || c == NULL || in == NULL || in->read == NULL || out == NULL ||
        out_len == NULL)
    {
        return XMIP_E_INVALID;
    }
    *out = NULL;
    *out_len = 0;
    uint8_t *bytes = NULL;
    size_t len = 0;
    size_t cap = 0;
    for (;;)
    {
        if (cap - len < 4096)
        {
            size_t grown = cap == 0 ? 8192 : cap * 2;
            uint8_t *bigger = realloc(bytes, grown);
            if (bigger == NULL)
            {
                free(bytes);
                return XMIP_E_CAPACITY;
            }
            bytes = bigger;
            cap = grown;
        }
        int64_t got = in->read(in->ctx, bytes + len, cap - len);
        if (got < 0)
        {
            free(bytes);
            return (XmipStatus)got;
        }
        if (got == 0)
        {
            break;
        }
        len += (size_t)got;
    }
    char *why = xmipGoJudge(c->descriptor, c->descriptor_len, bytes, len);
    free(bytes);
    if (why == NULL)
    {
        return XMIP_OK;
    }
    strncpy(s->message, why, XMIP_GO_MESSAGE_MAX - 1);
    s->message[XMIP_GO_MESSAGE_MAX - 1] = '\0';
    free(why);
    s->diagnostic = (XmipDiagnostic){
        .code = XMIP_E_CONTRACT,
        .message = literal(s->message),
        .location = literal(""),
        .offset = UINT64_MAX,
    };
    *out = &s->diagnostic;
    *out_len = 1;
    return XMIP_E_CONTRACT;
}

static XmipStatus implies([[maybe_unused]] void *state, void *contract, XmipStr key,
                          XmipStr *out)
{
    const Contract *c = contract;
    if (c == NULL || out == NULL)
    {
        return XMIP_E_INVALID;
    }
    if (key.len == sizeof "descriptor" - 1 && memcmp(key.ptr, "descriptor", key.len) == 0 &&
        c->descriptor_len > 0)
    {
        *out = str_of(c->descriptor, c->descriptor_len);
        return XMIP_OK;
    }
    return XMIP_E_NOT_FOUND;
}

static XmipStr last_error(void *state)
{
    State *s = state;
    return literal(s->error);
}

static void destroy(void *state)
{
    free(state);
}

static const XmipContractVtable VTABLE = {
    .header =
        {
            .trait_major = 1u,
            .trait_minor = 0u,
            .configure = configure,
            .start = start,
            .stop = stop,
        },
    .load = load,
    .release = release,
    .validate = validate,
    .implies = implies,
};

XMIP_EXPORT XmipStatus xmip_create_module_v1(const XmipHost *host, XmipModule *out)
{
    if (host == NULL || out == NULL)
    {
        return XMIP_E_INVALID;
    }
    if (host->abi_version != XMIP_ABI_VERSION)
    {
        return XMIP_E_UNSUPPORTED;
    }
    State *state = calloc(1, sizeof *state);
    if (state == NULL)
    {
        return XMIP_E_CAPACITY;
    }
    *out = (XmipModule){
        .descriptor =
            {
                .abi_version = XMIP_ABI_VERSION,
                .provider = literal("core"),
                .module = literal("contract"),
                .standard = literal("go"),
                .trait_major = 1u,
                .trait_minor = 0u,
                .module_major = 0u,
                .module_minor = 1u,
                .module_patch = 0u,
            },
        .state = state,
        .vtable = &VTABLE,
        .last_error = last_error,
        .destroy = destroy,
    };
    return XMIP_OK;
}
