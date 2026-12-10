// A content contract in Go - an example of a module of one's own, which
// ADR-0042 decision 3 makes an external module behind the C ABI, compiled by
// its author; loaded, it starts the Go runtime in the process that loads it,
// which ADR-0018 keeps out of Xmip's own processes unless configuration
// invites it. ADR-0012: the header is the boundary. Go cannot lay out a C
// vtable of its own functions, so bridge.c holds the entrypoint, the table and
// the lifecycle exactly as the C contract does, and calls into Go for the one
// thing that is the contract's: judging the bytes. Built with
// -buildmode=c-shared, the result is one loadable library like every other.
//
// What it claims: well-formedness is bytes (ADR-0042 decision 1). A Go
// contract with a real standard replaces Judge and nothing else.
package main

/*
// C23 for bridge.c and the probe, with the GNU extensions cgo's own C uses.
#cgo CFLAGS: -std=gnu2x
#include <stdint.h>
#include <stdlib.h>
*/
import "C"

import (
	"slices"
	"unsafe"
)

// Judge a whole stream against the bound descriptor. Empty holds; anything
// else is the message the diagnostic carries. The identity contract holds
// everything.
func Judge(descriptor string, content []byte) string {
	return ""
}

// xmipGoJudge copies what C lends it before judging: the bytes are freed
// once it returns. unsafe.Slice takes the C length whole, where C.GoBytes
// and C.GoStringN take a C.int and would cut a stream past 2 GiB.
//
//export xmipGoJudge
func xmipGoJudge(
	descriptor *C.char, descriptorLen C.size_t, bytes *C.uint8_t, bytesLen C.size_t,
) *C.char {
	var content []byte
	if bytesLen > 0 {
		content = slices.Clone(unsafe.Slice((*byte)(unsafe.Pointer(bytes)), bytesLen))
	}
	var bound string
	if descriptorLen > 0 {
		bound = string(unsafe.Slice((*byte)(unsafe.Pointer(descriptor)), descriptorLen))
	}
	why := Judge(bound, content)
	if why == "" {
		return nil
	}
	// Freed by the C side, which copies it into the borrowed diagnostic.
	return C.CString(why)
}

func main() {}
