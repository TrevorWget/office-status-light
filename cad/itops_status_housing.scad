// IT Ops door status light - housing + 3-compartment light baffle
// Units: millimetres.
//
// *** ALL DIMENSIONS ARE ESTIMATES. Measure the door before printing. ***
// Key measurements to take (see README):
//   name_pitch    - vertical centre-to-centre distance between neighbouring names
//   zone_h        - height of one lit cell (must be < name_pitch - divider)
//   zone_w        - width of one lit cell
//   clear_beside  - clear frosted glass beside the names (limits outer width)
//
// Coordinate system: X = across the door, Y = up the door, Z = away from the glass.
// Z = 0 is the face that presses against the glass.
//
// Parts (3 printed pieces):
//   baffle - shell with 3 light cells open toward the glass, electronics bay behind
//   plate  - LED plate that closes the back of the light cells; LED strips stick to
//            its glass-facing side; one wire slot per cell
//   back   - back cover with optional button holes (one per person)
//
// part = "assembly" | "exploded" | "baffle" | "back" | "plate" | "print_plate"
//   print_plate lays the three pieces flat, glass face down, for slicing.

part = "assembly";

/* [Name alignment - MEASURE] */
name_pitch   = 45;   // ESTIMATE: centre-to-centre spacing of the three names
zone_h       = 26;   // ESTIMATE: lit-cell height
zone_w       = 44;   // ESTIMATE: lit-cell width

/* [Walls] */
wall         = 2.4;  // outer wall thickness
divider      = 3.0;  // minimum wall thickness between cells (light isolation)
rim          = 5.0;  // flat border around the cells on the glass side (adhesive pads go here)
baffle_depth = 14;   // depth of the light cells (glass face to LED plate)

/* [Electronics bay, behind the LED plate] */
bay_depth    = 16;   // ESTIMATE: room for ESP32-C3 SuperMini + wiring (SuperMini ~22.5 x 18 mm)
back_wall    = 2.4;

/* [LED plate] */
plate_t      = 2.0;

/* [Features] */
usb_slot_w   = 12;   // USB-C cable exit slot in the bottom wall
usb_slot_h   = 7;
button_d     = 4.5;  // hole for 6x6 mm tactile button actuator (optional); 0 = omit
wire_slot    = 4.0;  // wire pass-through in the LED plate, one per cell

/* [Hidden] */
$fn = 48;
eps = 0.01;
zones = 3;

sep_t    = name_pitch - zone_h;                  // actual wall between neighbouring cells
assert(sep_t >= divider, "zone_h too large for name_pitch: cells would touch");
inner_h  = zone_h + (zones - 1) * name_pitch;     // top of top cell to bottom of bottom cell
outer_w  = zone_w + 2 * rim;
outer_h  = inner_h + 2 * rim;
shell_d  = baffle_depth + plate_t + bay_depth;   // baffle shell depth (back cover sits on top)
total_d  = shell_d + back_wall;

// ledge the LED plate rests on
ledge_in = 1.2;
plate_w  = outer_w - 2 * wall + 2 * ledge_in - 0.4;
plate_h  = outer_h - 2 * wall + 2 * ledge_in - 0.4;

function zone_y0(i) = rim + i * name_pitch;            // bottom edge of cell i (i=0 bottom)
function zone_cy(i) = zone_y0(i) + zone_h / 2;

module rounded_box(w, h, d, r = 3) {
  hull() for (x = [r, w - r], y = [r, h - r]) translate([x, y, 0]) cylinder(r = r, h = d);
}

// corner screw positions (in the rim border, clear of the rounded corners)
screw_pts = [[rim / 2 + 0.3, rim / 2 + 0.3], [outer_w - rim / 2 - 0.3, rim / 2 + 0.3],
             [rim / 2 + 0.3, outer_h - rim / 2 - 0.3], [outer_w - rim / 2 - 0.3, outer_h - rim / 2 - 0.3]];

// ---------------- Baffle ----------------
module baffle() {
  difference() {
    rounded_box(outer_w, outer_h, shell_d);
    // light cells, open toward the glass, down to the LED plate
    for (i = [0 : zones - 1])
      translate([rim, zone_y0(i), -eps])
        cube([zone_w, zone_h, baffle_depth + eps]);
    // recess for the LED plate
    translate([(outer_w - plate_w - 0.4) / 2, (outer_h - plate_h - 0.4) / 2, baffle_depth])
      cube([plate_w + 0.4, plate_h + 0.4, plate_t + eps]);
    // electronics bay
    translate([wall, wall, baffle_depth + plate_t])
      cube([outer_w - 2 * wall, outer_h - 2 * wall, bay_depth + eps]);
    // USB-C cable exit, bottom wall, centred in the bay
    translate([outer_w / 2 - usb_slot_w / 2, -eps, baffle_depth + plate_t + (bay_depth - usb_slot_h) / 2])
      cube([usb_slot_w, wall + 2 * eps, usb_slot_h]);
    // screw pilots from the back
    for (p = screw_pts)
      translate([p[0], p[1], shell_d - 8]) cylinder(d = 2.6, h = 8 + eps);
    // shallow groove on the glass-side rim for a foam/felt light-seal gasket
    difference() {
      translate([1.2, 1.2, -eps]) rounded_box(outer_w - 2.4, outer_h - 2.4, 0.8 + eps, 2);
      translate([rim - 1.0, rim - 1.0, -2 * eps]) cube([outer_w - 2 * rim + 2.0, outer_h - 2 * rim + 2.0, 0.8 + 4 * eps]);
    }
  }
}

// ---------------- LED plate ----------------
module led_plate() {
  difference() {
    cube([plate_w, plate_h, plate_t]);
    for (i = [0 : zones - 1]) {
      // slot near the right edge of each cell, for the strip's wires to the bay
      cy = zone_cy(i) - (outer_h - plate_h) / 2;
      cx = outer_w / 2 - (outer_w - plate_w) / 2 + zone_w / 2 - wire_slot - 1;
      translate([cx, cy - wire_slot / 2, -eps]) cube([wire_slot, wire_slot, plate_t + 2 * eps]);
    }
  }
}

// ---------------- Back cover ----------------
module back_cover() {
  difference() {
    rounded_box(outer_w, outer_h, back_wall);
    if (button_d > 0)
      for (i = [0 : zones - 1])
        translate([outer_w / 2, zone_cy(i), -eps]) cylinder(d = button_d, h = back_wall + 2 * eps);
    for (p = screw_pts)
      translate([p[0], p[1], -eps]) {
        cylinder(d = 3.4, h = back_wall + 2 * eps);
        translate([0, 0, back_wall - 1.2]) cylinder(d = 6.0, h = 1.2 + 2 * eps); // head recess
      }
    // small vents near the top edge
    for (k = [-1 : 1])
      translate([outer_w / 2 + k * 6 - 1, outer_h - rim / 2 - 1, -eps]) cube([2, 2, back_wall + 2 * eps]);
  }
}

plate_pos = [(outer_w - plate_w) / 2, (outer_h - plate_h) / 2, baffle_depth];

module assembly(e = 0) {
  color("black") baffle();
  color("white") translate([plate_pos[0], plate_pos[1], plate_pos[2] + e]) led_plate();
  color("dimgray") translate([0, 0, shell_d + 2 * e]) back_cover();
}

if (part == "baffle") baffle();
else if (part == "back") back_cover();
else if (part == "plate") led_plate();
else if (part == "exploded") assembly(14);
else if (part == "print_plate") {
  translate([0, outer_h, shell_d]) rotate([180, 0, 0]) baffle();    // glass face down
  translate([outer_w + 8, 0, 0]) led_plate();
  translate([outer_w + 8, plate_h + 8, 0]) back_cover();
}
else assembly();

echo(str("OUTER SIZE W x H x D (mm): ", outer_w, " x ", outer_h, " x ", total_d));
echo(str("Wall between cells (mm): ", sep_t));
