#+private
package timezone

import "core:mem"
import "core:os"
import "core:strings"
import "core:time/datetime"
import "core:path/filepath"

load_local_region :: proc(allocator: mem.Allocator) -> (region: ^datetime.TZ_Region, ok: bool) {
	path, err := os.get_absolute_path("/etc/localtime", allocator)
	if err != nil {
		return nil, err == .Not_Exist
	}
	defer delete(path, allocator)

	name := "local"
	marker :: "/zoneinfo/"
	if marker_at := strings.index(path, marker); marker_at >= 0 {
		name = path[marker_at + len(marker):]
	}
	return load_tzif_file(path, name, allocator)
}

_region_load :: proc(_reg_str: string, allocator := context.allocator) -> (out_reg: ^datetime.TZ_Region, success: bool) {
	reg_str := _reg_str
	if reg_str == "UTC" {
		return nil, true
	}

	local_name := ""
	defer delete(local_name, allocator)
	if reg_str == "local" {
		ok: bool
		local_name, ok = os.lookup_env("TZ", allocator)
		if !ok {
			return load_local_region(allocator)
		}
		if local_name == "" || local_name == "UTC" {
			return nil, true
		}
		reg_str = local_name
	}

	tzdir_str, tzdir_ok := os.lookup_env("TZDIR", allocator)
	defer if tzdir_ok { delete(tzdir_str, allocator) }

	if tzdir_ok {
		region_path, err := filepath.join({tzdir_str, reg_str}, allocator)
		if err != nil { return nil, false }
		defer delete(region_path, allocator)

		if tz_reg, ok := load_tzif_file(region_path, reg_str, allocator); ok {
			return tz_reg, true
		}
	}

	db_paths := []string{"/usr/share/zoneinfo", "/share/zoneinfo", "/etc/zoneinfo"}
	for db_path in db_paths {
		region_path, err := filepath.join({db_path, reg_str}, allocator)
		if err != nil { return nil, false}
		defer delete(region_path, allocator)

		if tz_reg, ok := load_tzif_file(region_path, reg_str, allocator); ok {
			return tz_reg, true
		}
	}

	return nil, false
}
