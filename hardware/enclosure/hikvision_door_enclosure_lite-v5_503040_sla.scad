// =========================================================================
// 海康门禁无线“核按钮”双键控制器 3D 打印外壳 — 轻量化省料版 v5 (SLA / 嘉立创 X 树脂优化版)
// 基于 hikvision_door_enclosure_lite-v5_503040.scad 修复结构缺陷并针对 X 树脂光固化优化：
//   [关键修复 1] 原版四角 M3 螺柱 (offset 5.5, r=3.1, h=11) 与侧壁 (wall=1.6) 间存在 0.8mm 悬空，
//                与顶壁 (z=27.8) 间存在 16.8mm 悬空，属于 4 个完全浮空的孤岛壳体！
//                -> 已延长至顶壁 (h=inner_top_z) 并通过角部加强筋与两面侧壁熔合为单一实体。
//   [关键修复 2] 原版底盖嵌入式止口凸缘与四角 M3 螺柱干涉，导致合盖顶死！
//                -> 已在底盖止口上避让切除四角螺柱位置，保证顺畅合盖。
//   [关键修复 3] 原版顶壳内 TP4056 挡槽 (z=0..5) 底部悬空、仅右端贴壁，SLA 易翘曲断裂！
//                -> 已迁移至底盖内表面一体成型，并增设底托筋稳稳承托 TP4056 PCB。
//   [X 树脂优化] 1. 壁厚/底厚 1.6 -> 1.8 mm (仍稳在 30mm 按键卡扣 1.5~3.0mm 区间，抗摔抗裂更佳)
//                2. M3 螺柱底孔 Ø2.6 -> Ø2.85 mm + 孔口倒角 (防止 X 树脂偏脆拧螺丝开裂)
//                3. 上下盖配合公差 0.25 -> 0.30 mm (适配 SLA 表面公差与喷砂)
//                4. WS2812B 限位框适配 10.0×14.0mm 小板 (LED1 5.0,4.8 对齐 Ø5.2mm 孔, J1 在背面)
//                5. 圆角与孔洞细分 $fn = 96，表面更光滑，无悬空孤岛，单一封闭流形
// =========================================================================

$fn = 96;

// --- 外壳主体尺寸 (mm) ---
outer_l   = 92;     // X 轴长度
outer_w   = 64;     // Y 轴宽度
outer_h   = 31;     // Z 轴总高度 (内净高 27.4mm)
wall      = 1.8;    // X 树脂优化：侧壁与顶壁 1.8mm (适配 30mm 按键卡扣 1.5~3.0mm)
bottom_t  = 1.8;    // 底盖厚度 1.8mm
corner_r  = 4.5;    // 外圆角半径
fit_tol   = 0.30;   // SLA 上下盖配合公差

// --- 螺柱与配合参数 ---
boss_offset = 5.5;
boss_od     = 6.4;  // X 树脂适当加粗螺柱壁厚防开裂
boss_hole_d = 2.85; // X 树脂 M3 螺丝底孔 (比 PLA Ø2.6 略大防爆柱)
boss_hole_h = 10.5; // 螺孔深度

// --- 可选开孔开关 ---
enable_sma_hole = false; // 默认 false：封闭左侧 SMA 孔，适配内置 2.4GHz FPC 贴片天线

// --- 实测 WS2812B LED 小板参数 (10.0 × 14.0 mm, LED1 中心 5.0, 4.8, J1 在背面) ---
led_pcb_w    = 10.0;
led_pcb_h    = 14.0;
led_center_x = 5.0;
led_center_y = 4.8;
led_fit_tol  = 0.4;

led_hole_x = outer_l / 2; // 46.0 mm (顶部居中)
led_hole_y = 11.0;        // 距前外沿 11.0mm

// --- TP4056 (28 × 17 mm) 中心 Y ---
tp_cy = outer_w / 2 + 7;  // 39.0 mm

// "both" = 并排预览, "top" = 顶壳, "bottom" = 底盖
part = "both";

module rounded_box(l, w, h, r) {
    hull() {
        for (x = [r, l - r], y = [r, w - r]) {
            translate([x, y, 0]) cylinder(r = r, h = h);
        }
    }
}

// =========================================================================
// 顶壳 (全连通单一实体：四角螺柱直通顶壁 + 角部加强筋熔合侧壁)
// =========================================================================
module top_shell() {
    inner_top_z = outer_h - bottom_t - wall; // 27.4 mm

    difference() {
        union() {
            // 外壳主体
            difference() {
                rounded_box(outer_l, outer_w, outer_h - bottom_t, corner_r);
                translate([wall, wall, -0.1])
                    rounded_box(outer_l - 2*wall, outer_w - 2*wall, inner_top_z + 0.1, corner_r - wall/2);
            }

            // 四角 M3 螺柱：通高连接到顶壁 (z=0..inner_top_z)，并用加强筋熔合至两面侧壁
            for (x = [boss_offset, outer_l - boss_offset], y = [boss_offset, outer_w - boss_offset]) {
                gx = (x < outer_l/2) ? wall - 0.1 : outer_l - wall + 0.1;
                gy = (y < outer_w/2) ? wall - 0.1 : outer_w - wall + 0.1;
                // 主螺柱通顶
                translate([x, y, 0]) cylinder(d = boss_od, h = inner_top_z + 0.2);
                // X 方向连壁加强筋
                hull() {
                    translate([x, y, 0]) cylinder(d = boss_od * 0.85, h = inner_top_z + 0.2);
                    translate([gx, y, 0]) cylinder(d = 2.0, h = inner_top_z + 0.2);
                }
                // Y 方向连壁加强筋
                hull() {
                    translate([x, y, 0]) cylinder(d = boss_od * 0.85, h = inner_top_z + 0.2);
                    translate([x, gy, 0]) cylinder(d = 2.0, h = inner_top_z + 0.2);
                }
            }

            // 顶壳内壁 WS2812B 小板 (10.0 × 14.0 mm) 偏心精准限位框
            pocket_wall  = 1.6; // X 树脂适度加厚至 1.6mm
            pocket_h_z   = 4.0;
            pocket_in_w  = led_pcb_w + 2 * led_fit_tol;    // 10.8 mm
            pocket_in_h  = led_pcb_h + 2 * led_fit_tol;    // 14.8 mm
            pocket_out_w = pocket_in_w + 2 * pocket_wall;  // 14.0 mm
            pocket_out_h = pocket_in_h + 2 * pocket_wall;  // 18.0 mm

            pocket_x0 = led_hole_x - led_center_x - led_fit_tol - pocket_wall;
            pocket_y0 = led_hole_y - led_center_y - led_fit_tol - pocket_wall;

            translate([pocket_x0, pocket_y0, inner_top_z - pocket_h_z]) {
                difference() {
                    cube([pocket_out_w, pocket_out_h, pocket_h_z + 0.2]);
                    translate([pocket_wall, pocket_wall, -0.1])
                        cube([pocket_in_w, pocket_in_h, pocket_h_z + 0.4]);
                    // 内侧 (+Y 边) 8.4mm 出线槽，供 PH2.0 3P 线束自然引出
                    translate([(pocket_out_w - 8.4)/2, pocket_out_h - pocket_wall - 0.2, -0.1])
                        cube([8.4, pocket_wall + 0.4, pocket_h_z + 0.4]);
                }
            }
        }

        // --- 所有开孔集中切削，确保不误填孔 ---

        // 0. 四角 M3 螺柱底孔 + 孔口 0.4mm 防裂导角
        for (x = [boss_offset, outer_l - boss_offset], y = [boss_offset, outer_w - boss_offset]) {
            translate([x, y, -0.1]) cylinder(d = boss_hole_d, h = boss_hole_h + 0.1);
            translate([x, y, -0.05]) cylinder(d1 = boss_hole_d + 0.8, d2 = boss_hole_d, h = 0.6);
        }

        // 1. 顶部两个 30mm 矮身卡式街机按键孔 (Ø30.2mm，外沿 Ø33mm，中心距 40mm)
        for (bx = [outer_l/2 - 20, outer_l/2 + 20]) {
            translate([bx, outer_w/2 + 6, inner_top_z - 0.5])
                cylinder(d = 30.2, h = wall + 1.5);
        }

        // 2. 顶部 WS2812B 透光孔 (Ø5.2mm，严格对齐 LED1 (5.0, 4.8))
        translate([led_hole_x, led_hole_y, inner_top_z - 0.5])
            cylinder(d = 5.2, h = wall + 1.5);

        // 3. 右侧壁：TP4056 Type-C 充电口 (居中于 Y=39mm，底沿向上 6.5mm)
        translate([outer_l - wall - 0.6, tp_cy, 6.5])
            rotate([0, 90, 0])
                hull() {
                    translate([0, -3.6, 0]) cylinder(d = 4.0, h = wall + 1.6);
                    translate([0,  3.6, 0]) cylinder(d = 4.0, h = wall + 1.6);
                }

        // 4. 右侧壁：TP4056 双色充电灯观察孔 (Ø2.2mm × 2，间距 7.0mm)
        for (dy = [-3.5, 3.5]) {
            translate([outer_l - wall - 0.6, tp_cy + dy, 11.0])
                rotate([0, 90, 0])
                    cylinder(d = 2.2, h = wall + 1.6);
        }

        // 5. 左侧壁：可选 SMA 外置天线孔 (默认关闭)
        if (enable_sma_hole) {
            translate([-0.5, outer_w/2 - 12, 14.0])
                rotate([0, 90, 0])
                    cylinder(d = 6.5, h = wall + 1.6);
        }
    }
}

// =========================================================================
// 底盖 (左侧 503040 电池仓 + 右下 ESP32 托架 + 右上 TP4056 限位槽 + 避让螺柱止口)
// =========================================================================
module bottom_lid() {
    union() {
    difference() {
        union() {
            rounded_box(outer_l, outer_w, bottom_t, corner_r);
            // 嵌入式止口凸缘：沿四条直边布置在四角螺柱之间，彻底避免与螺柱及圆角产生相切坏边
            lip_w = 1.4;
            lip_h = 2.0;
            lip_x0 = 10.5;
            lip_x1 = outer_l - 10.5;
            lip_y0 = 10.5;
            lip_y1 = outer_w - 10.5;
            translate([lip_x0, wall + fit_tol, bottom_t - 0.2])
                cube([lip_x1 - lip_x0, lip_w, lip_h + 0.2]);
            translate([lip_x0, outer_w - wall - fit_tol - lip_w, bottom_t - 0.2])
                cube([lip_x1 - lip_x0, lip_w, lip_h + 0.2]);
            translate([wall + fit_tol, lip_y0, bottom_t - 0.2])
                cube([lip_w, lip_y1 - lip_y0, lip_h + 0.2]);
            translate([outer_l - wall - fit_tol - lip_w, lip_y0, bottom_t - 0.2])
                cube([lip_w, lip_y1 - lip_y0, lip_h + 0.2]);
        }
        // 四角 M3 沉头螺丝孔
        for (x = [boss_offset, outer_l - boss_offset], y = [boss_offset, outer_w - boss_offset]) {
            translate([x, y, -0.1]) cylinder(d = 3.4, h = bottom_t + 1.2);
            translate([x, y, -0.05]) cylinder(d1 = 6.2, d2 = 3.4, h = 1.5);
        }
    }

    // 503040 锂电池限位围框 (电池 30 × 40 mm -> 内空 31.0 × 41.0 mm，左侧居中放置，嵌入底板 0.2mm 熔合为单一实体)
    translate([10.0, 10.1, bottom_t - 0.2]) {
        difference() {
            cube([34.2, 44.2, 4.4]);
            translate([1.6, 1.6, 0.2]) cube([31.0, 41.0, 4.4]);
            // 右侧留出 18mm 走线缺口
            translate([32.0, 13.1, 0.2]) cube([3.0, 18.0, 4.4]);
        }
    }

    // ESP32-C3 Pro Mini 垫高托架 (右下角，内空 23.0 × 18.5 mm，嵌入底板 0.2mm)
    translate([56.0, 6.0, bottom_t - 0.2]) {
        difference() {
            cube([26.2, 21.7, 2.4]);
            translate([1.6, 1.6, 1.2]) cube([23.0, 18.5, 1.5]);
        }
    }

    // TP4056 (28 × 17 mm) 限位挡槽与底托筋 (从悬空的顶壳迁移至底盖，嵌入底板 0.2mm 熔合为单一实体)
    translate([outer_l - wall - 28.5, tp_cy - 10.4, bottom_t - 0.2]) cube([28.5, 1.6, 5.4]);
    translate([outer_l - wall - 28.5, tp_cy + 8.8,  bottom_t - 0.2]) cube([28.5, 1.6, 5.4]);
    // 两侧各 2.8mm 高底托台阶，使 Type-C 口居中对齐顶壳侧壁开孔
    translate([outer_l - wall - 28.5, tp_cy - 8.9, bottom_t - 0.2]) cube([28.5, 1.9, 3.0]);
    translate([outer_l - wall - 28.5, tp_cy + 7.0, bottom_t - 0.2]) cube([28.5, 1.9, 3.0]);
    }
}

if (part == "top") {
    top_shell();
} else if (part == "bottom") {
    bottom_lid();
} else {
    top_shell();
    translate([0, outer_w + 14, 0]) bottom_lid();
}
