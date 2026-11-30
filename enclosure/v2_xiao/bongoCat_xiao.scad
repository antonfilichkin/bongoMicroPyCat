// ============================================================
// BongoCat Enclosure v2 — Seeed XIAO ESP32C3
// OpenSCAD parametric design
//
// Features:
//   - Fits XIAO ESP32C3 (21 × 17.8 mm)
//   - Fits 0.96" SSD1306 OLED (27 × 27 mm PCB)
//   - Fits slim LiPo: 502030 (5 × 20 × 30 mm, ~200 mAh)
//   - 3× TTP223 touch pad windows: left side, right side, top
//   - USB-C slot on bottom edge
//   - Cat ear bumps on top
//   - Snap-fit lid (no screws needed)
//   - Display sits behind front bezel window
//
// Print settings:
//   - Layer height: 0.15–0.2 mm
//   - Walls: 3 perimeters
//   - Infill: 20% gyroid
//   - Material: PLA or PETG
//   - Support: None needed (designed for support-free printing)
//
// Two files to print:
//   - Shell (bottom half, holds everything)
//   - Lid   (top half, snaps on)
// ============================================================

// ---- RENDER CONTROL ----
// Uncomment one at a time to export:
//render_shell();
//render_lid();
render_assembly();   // preview both together


// ============================================================
//  Parameters
// ============================================================

// --- Internal cavity dimensions ---
inner_w = 54;    // mm — width  (X)
inner_h = 36;    // mm — height (Y)
inner_d = 20;    // mm — depth  (Z, into the case)

wall   = 1.8;    // shell wall thickness
radius = 3.0;    // outer corner radius
$fn    = 48;     // curve segments (increase for smoother print)

// --- Display cutout (0.96" OLED active area + small margin) ---
oled_w = 26;     // window width
oled_h = 14;     // window height
oled_x = (inner_w - oled_w) / 2;   // centred horizontally
oled_y = (inner_h - oled_h) / 2;   // centred vertically

// --- Touch pad windows (TTP223 PCB is ~10×8 mm, window slightly smaller) ---
touch_window_w = 10;
touch_window_h =  8;

// --- XIAO ESP32C3 PCB ---
xiao_w  = 21.0;
xiao_h  = 17.8;
xiao_z  =  3.5;   // PCB + components height (bottom of board)

// --- LiPo 502030 ---
lipo_w  = 20;
lipo_h  = 30;
lipo_z  =  5;

// --- USB-C slot ---
usbc_w = 10;
usbc_h =  4;

// --- Snap tab ---
snap_h    = 1.6;
snap_d    = 1.2;
snap_gap  = 0.2;   // clearance

// --- Cat ears ---
ear_base  = 10;
ear_height = 7;

outer_w = inner_w + 2 * wall;
outer_h = inner_h + 2 * wall;
outer_d = inner_d + wall;      // open top, solid bottom

// ============================================================
//  Helpers
// ============================================================

module rounded_box(w, h, d, r) {
    hull() {
        for (dx = [r, w - r])
        for (dy = [r, h - r])
            translate([dx, dy, 0])
                cylinder(r=r, h=d);
    }
}

module shell_body() {
    difference() {
        // Outer shell
        rounded_box(outer_w, outer_h, outer_d, radius);

        // Inner cavity (open top)
        translate([wall, wall, wall])
            cube([inner_w, inner_h, outer_d]);

        // --- OLED window in front face ---
        // Front face is at Y=0, we cut from outside through the wall
        translate([wall + oled_x, -0.1, wall + (inner_d - oled_h) / 2])
            cube([oled_w, wall + 0.2, oled_h]);

        // --- USB-C slot on bottom edge (Y = 0, centre, floor of cavity) ---
        usbc_x = (outer_w - usbc_w) / 2;
        translate([usbc_x, -0.1, wall - 0.1])
            cube([usbc_w, wall + 0.2, usbc_h]);

        // --- Left touch pad window ---
        touch_z = wall + inner_d / 2 - touch_window_h / 2;
        translate([-0.1, wall + (inner_h - touch_window_w) / 2, touch_z])
            cube([wall + 0.2, touch_window_w, touch_window_h]);

        // --- Right touch pad window ---
        translate([outer_w - wall - 0.1, wall + (inner_h - touch_window_w) / 2, touch_z])
            cube([wall + 0.2, touch_window_w, touch_window_h]);
    }
}

module pcb_standoffs() {
    // 4 standoffs for XIAO ESP32C3 (M2 style, 2 mm dia post, 2.5 mm height)
    standoff_r = 1.0;
    standoff_h = 2.5;
    post_r     = 2.0;

    xiao_ox = wall + (inner_w - xiao_w) / 2;
    xiao_oy = wall + (inner_h - xiao_h) / 2;

    for (px = [xiao_ox, xiao_ox + xiao_w])
    for (py = [xiao_oy, xiao_oy + xiao_h])
        translate([px, py, wall])
            difference() {
                cylinder(r=post_r,    h=standoff_h);
                cylinder(r=standoff_r, h=standoff_h + 0.1);
            }
}

module snap_tabs_shell() {
    // 2 tabs on each long side (Y sides), midpoint of depth
    tab_z = wall + inner_d / 2;
    for (side = [0, 1])
    for (pos  = [inner_w * 0.25, inner_w * 0.75]) {
        mirror([0, side, 0])
        translate([wall + pos, outer_h, tab_z]) {
            rotate([90, 0, 0])
                linear_extrude(height=snap_d + snap_gap)
                    polygon([[0,0],[snap_h,0],[0,snap_h * 0.6]]);
        }
    }
}

module cat_ears_lid() {
    // Two triangular cat ears on the top (back) of the lid
    ear_offset_x = outer_w * 0.22;
    for (ex = [ear_offset_x, outer_w - ear_offset_x]) {
        translate([ex - ear_base/2, outer_h - 0.1, outer_d])
            linear_extrude(height=wall + 0.2)
                polygon([[0,0],[ear_base,0],[ear_base/2, ear_height]]);
    }
}

module lid_body() {
    lid_h = wall * 2;   // thin lid, just a cap
    difference() {
        union() {
            // Lid plate
            rounded_box(outer_w, outer_h, lid_h, radius);

            // Top touch window bump — raised rim so finger aligns naturally
            top_touch_x = (outer_w - touch_window_w * 1.5) / 2;
            top_touch_y = wall + (inner_h - touch_window_w) / 2;
            translate([top_touch_x, top_touch_y, lid_h - 0.1])
                rounded_box(touch_window_w * 1.5, touch_window_w, 1.2, 1.5);

            // Cat ears
            cat_ears_lid();

            // Snap receiver lips (match shell tabs)
            tab_z_lid = 0;
            for (side = [0, 1])
            for (pos  = [inner_w * 0.25, inner_w * 0.75]) {
                mirror([0, side, 0])
                translate([wall + pos, outer_h, tab_z_lid]) {
                    rotate([90, 0, 0])
                        linear_extrude(height=snap_d)
                            polygon([[0,0],[snap_h,0],[0,snap_h * 0.6]]);
                }
            }
        }

        // Top touch window opening (thinner membrane — 0.4 mm, touchable through plastic)
        top_touch_cut_x = (outer_w - touch_window_w) / 2;
        top_touch_cut_y = wall + (inner_h - touch_window_h) / 2;
        translate([top_touch_cut_x, top_touch_cut_y, lid_h - 0.4])
            cube([touch_window_w, touch_window_h, lid_h]);

        // Label recess (optional: "BONGO" text, 0.3 mm deep)
        translate([wall + 2, wall + 2, lid_h - 0.3])
            linear_extrude(0.4)
                text("BONGO", size=5, font="Liberation Sans:style=Bold");
    }
}

// ============================================================
//  Render modules
// ============================================================

module render_shell() {
    color("SteelBlue")
        union() {
            shell_body();
            pcb_standoffs();
            snap_tabs_shell();
        }
}

module render_lid() {
    color("LightSteelBlue")
        lid_body();
}

module render_assembly() {
    render_shell();

    // Lid shown floating 5 mm above for preview
    translate([0, 0, outer_d + 5])
        render_lid();

    // Ghost components for fit check
    %translate([wall + (inner_w - oled_w - 1) / 2,
                -1,
                wall + (inner_d - 13) / 2])
        color("Gray", 0.4) cube([oled_w + 1, 4, 13]);    // OLED PCB

    %translate([wall + (inner_w - xiao_w) / 2,
                wall + (inner_h - xiao_h) / 2,
                wall + 2.5])
        color("Green", 0.4) cube([xiao_w, xiao_h, xiao_z]);  // XIAO

    %translate([wall + (inner_w - lipo_w) / 2,
                wall + inner_h - lipo_h - 2,
                wall])
        color("Gold", 0.4) cube([lipo_w, lipo_h, lipo_z]);   // LiPo
}
