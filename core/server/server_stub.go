//go:build !windows

package main

import (
	"ThroneCore/gen"
	"context"
	"errors"
	"runtime"
)

// SetSystemDNS has no non-Windows implementation yet. The Windows handler (server_windows.go)
// drives boxdns.DnsManagerInstance, which is Windows-only; there is no equivalent wired up for
// macOS/Linux. dispatch.go calls s.SetSystemDNS unconditionally on every platform, so without
// this method the core would not compile off Windows. Return an explicit error instead — the
// GUI already surfaces it (set_system_dns in mainwindow_rpc.cpp logs "Failed to set system
// dns: ...") rather than silently believing system DNS was set.
func (s *server) SetSystemDNS(ctx context.Context, in *gen.SetSystemDNSRequest) (*gen.EmptyResp, error) {
	return nil, errors.New("setting system DNS is not implemented on " + runtime.GOOS)
}
