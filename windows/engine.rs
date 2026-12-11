// The Win32 adapter owns the windows, DIBs and UTF-16 strings passed here.
// The event loop calls these functions on its sole GUI thread.
use crate::Random;
use std::ffi::c_void;
use std::ptr;

#[repr(C)]
#[derive(Clone, Copy)]
struct Rect {
    left: i32,
    top: i32,
    right: i32,
    bottom: i32,
}

#[repr(C)]
struct Phrase {
    text: *const u16,
    a: *const u16,
    b: *const u16,
    ra: *const u16,
    rb: *const u16,
}

#[repr(C)]
struct Scene {
    count: i32,
    mask: i32,
    who: [i32; 3],
    lines: [*const u16; 3],
    action: i32,
}

#[repr(C)]
struct Pet {
    win: *mut c_void,
    caption: *mut c_void,
    dc: *mut c_void,
    bitmap: *mut c_void,
    old: *mut c_void,
    out: *mut u32,
    id: i32,
    x: i32,
    y: i32,
    dir: i32,
    hidden: i32,
    last: i32,
    walking: i32,
    dragging: i32,
    pressed: i32,
    origin_x: i32,
    origin_y: i32,
    drag_x: i32,
    drag_y: i32,
    target_y: i32,
    button_y: i32,
    sprite_box: Rect,
    caption_box: Rect,
    line_buffer: [u16; 384],
    start_hop: u32,
    dazed: u32,
    pause_to: u32,
    until: u32,
    offer: *const Phrase,
    line: *const u16,
}

impl Pet {
    fn clear(&mut self) {
        self.line = ptr::null();
        self.offer = ptr::null();
    }

    fn eligible(&self) -> bool {
        self.hidden == 0 && self.pressed == 0 && self.dragging == 0
    }
}

#[repr(C)]
struct Win {
    random: u64,
    tick: u32,
    next_solo: u32,
    next_meeting: u32,
    next_beat: u32,
    paused: i32,
    hidden: i32,
    all_visible: i32,
    unused_pairs: i32,
    scene: *const Scene,
    attention: i32,
    used_attention: [i32; 8],
    state: i32,
    beat: i32,
    left_pos: [i32; 3],
    floor_pos: i32,
    last_scene: [i32; 8],
}

impl Win {
    fn future(&self, when: u32) -> bool {
        when != 0 && (when.wrapping_sub(self.tick) as i32) > 0
    }

    fn delay(&self, delta: u32) -> u32 {
        self.tick.wrapping_add(delta)
    }

    fn random(&mut self, n: usize) -> usize {
        let mut rng = Random::new(self.random);
        let index = rng.index(n);
        self.random = rng.0;
        index
    }

    fn choose(&mut self, n: usize, previous: i32) -> usize {
        if n <= 1 {
            0
        } else if previous < 0 {
            self.random(n)
        } else {
            (previous as usize + 1 + self.random(n - 1)) % n
        }
    }

    fn stop(&mut self, pets: &mut [Pet; 3]) {
        if self.state == 0 {
            return;
        }
        let mask = unsafe { (*self.scene).mask };
        for (i, pet) in pets.iter_mut().enumerate() {
            if member(mask, i) {
                pet.clear();
                pet.start_hop = 0;
                pet.dazed = 0;
            }
        }
        self.state = 0;
        self.scene = ptr::null();
        self.attention = 0;
        let delay = 17000 + self.random(12000) as u32;
        self.next_meeting = self.delay(delay);
    }

    fn begin(&mut self, pets: &mut [Pet; 3], area: Rect, mask: i32, scenes: &[Scene]) -> bool {
        if self.state != 0
            || self.paused != 0
            || self.hidden != 0
            || !matches!(mask, 3 | 5 | 6 | 7)
            || scenes.is_empty()
        {
            return false;
        }
        let mut order = [0; 3];
        let mut count = 0;
        let (mut sum_x, mut sum_y) = (0, 0);
        for (i, pet) in pets.iter().enumerate() {
            if member(mask, i) {
                if !pet.eligible() {
                    return false;
                }
                order[count] = i;
                count += 1;
                sum_x += pet.x;
                sum_y += pet.y;
            }
        }
        order[..count].sort_by_key(|&i| pets[i].x);
        let pool = mask as usize;
        let chosen = self.choose(scenes.len(), self.last_scene[pool]);
        self.last_scene[pool] = chosen as i32;
        self.scene = &scenes[chosen];

        let choices = (0..8)
            .filter(|&j| (mask & j) == j)
            .fold(0, |all, j| all | (1 << j));
        if self.used_attention[pool] & choices == 0 {
            self.used_attention[pool] = choices;
        }
        let index = self.random(self.used_attention[pool].count_ones() as usize);
        self.attention = (0..8)
            .filter(|&j| self.used_attention[pool] & (1 << j) != 0)
            .nth(index)
            .expect("nonempty attention choices");
        self.used_attention[pool] &= !(1 << self.attention);

        let count_i = count as i32;
        let gap = ((area.right - area.left - 230) / (count_i - 1)).clamp(75, 228);
        let margin = 115 + (count_i - 1) * gap / 2;
        let centre = bounded(sum_x / count_i, area.left + margin, area.right - margin);
        self.floor_pos = bounded(sum_y / count_i, area.top + 195, area.bottom - 26);
        for (rank, &i) in order[..count].iter().enumerate() {
            self.left_pos[i] = centre + (2 * rank as i32 - (count_i - 1)) * gap / 2;
            let pet = &mut pets[i];
            pet.clear();
            pet.pause_to = 0;
            pet.start_hop = 0;
        }
        self.state = 1;
        self.beat = 0;
        self.next_beat = self.delay(15000);
        true
    }

    fn speaking(&self, pet: &Pet) -> bool {
        !pet.line.is_null()
            && self.future(pet.until)
            && pet.start_hop == 0
            && pet.pressed == 0
            && pet.dragging == 0
    }
}

fn member(mask: i32, index: usize) -> bool {
    mask & (1 << index) != 0
}

fn bounded(value: i32, low: i32, high: i32) -> i32 {
    value.clamp(low, high.max(low))
}

unsafe fn say(
    game: &Win,
    pet: &mut Pet,
    line: *const u16,
    offer: *const Phrase,
    duration: u32,
    username: *const u16,
) {
    let tag = [123, 117, 115, 117, 97, 114, 105, 111, 125]; // {usuario}
    let mut input = 0;
    let mut output = 0;
    while *line.add(input) != 0 && output + 1 < pet.line_buffer.len() {
        if tag
            .iter()
            .enumerate()
            .all(|(offset, &ch)| *line.add(input + offset) == ch)
        {
            let mut n = 0;
            while *username.add(n) != 0 && output + 1 < pet.line_buffer.len() {
                pet.line_buffer[output] = *username.add(n);
                n += 1;
                output += 1;
            }
            input += tag.len();
        } else {
            pet.line_buffer[output] = *line.add(input);
            input += 1;
            output += 1;
        }
    }
    if output > 0 && (0xd800..=0xdbff).contains(&pet.line_buffer[output - 1]) {
        output -= 1;
    }
    pet.line_buffer[output] = 0;
    pet.line = pet.line_buffer.as_ptr();
    pet.offer = offer;
    pet.until = game.delay(duration);
}

#[no_mangle]
unsafe extern "C" fn digi_win_init(out: *mut Win, seed: u64, tick: u32) {
    let mut game: Win = std::mem::zeroed();
    game.random = seed.max(1);
    game.tick = tick;
    game.all_visible = -1;
    game.last_scene = [-1; 8];
    out.write(game);
}

#[no_mangle]
extern "C" fn digi_win_future(game: &Win, when: u32) -> i32 {
    game.future(when) as i32
}

#[no_mangle]
unsafe extern "C" fn digi_win_speech(
    game: &Win,
    pet: &mut Pet,
    line: *const u16,
    offer: *const Phrase,
    duration: u32,
    username: *const u16,
) {
    say(game, pet, line, offer, duration, username);
}

#[no_mangle]
unsafe extern "C" fn digi_win_solo(
    game: &mut Win,
    pet: &mut Pet,
    jump: i32,
    phrases: *const Phrase,
    count: i32,
    username: *const u16,
) {
    let index = game.choose(count as usize, pet.last);
    pet.last = index as i32;
    let phrase = phrases.add(index);
    let offer = if (*phrase).a.is_null() {
        ptr::null()
    } else {
        phrase
    };
    say(
        game,
        pet,
        (*phrase).text,
        offer,
        if offer.is_null() { 4600 } else { 10000 },
        username,
    );
    if jump != 0 {
        pet.start_hop = game.tick;
    }
}

#[no_mangle]
extern "C" fn digi_win_stop(game: &mut Win, pets: &mut [Pet; 3]) {
    game.stop(pets);
}

#[no_mangle]
unsafe extern "C" fn digi_win_begin(
    game: &mut Win,
    pets: &mut [Pet; 3],
    area: Rect,
    mask: i32,
    scenes: *const Scene,
    count: i32,
) -> i32 {
    if count <= 0 {
        return 0;
    }
    game.begin(
        pets,
        area,
        mask,
        std::slice::from_raw_parts(scenes, count as usize),
    ) as i32
}

#[no_mangle]
extern "C" fn digi_win_pair(game: &mut Win, pets: &[Pet; 3]) -> i32 {
    let choices = [3, 5, 6];
    let allowed = choices
        .iter()
        .enumerate()
        .filter(|(_, &mask)| {
            game.hidden == 0
                && pets
                    .iter()
                    .enumerate()
                    .all(|(i, p)| !member(mask, i) || p.eligible())
        })
        .fold(0i32, |available, (index, _)| available | (1 << index));
    if game.unused_pairs & allowed == 0 {
        game.unused_pairs = allowed;
    }
    let count = (allowed & game.unused_pairs).count_ones() as usize;
    if count == 0 {
        return 0;
    }
    let index = game.random(count);
    let selected = (0..3)
        .filter(|&i| member(allowed & game.unused_pairs, i))
        .nth(index)
        .expect("nonempty pair choices");
    game.unused_pairs &= !(1 << selected);
    choices[selected]
}

#[no_mangle]
unsafe extern "C" fn digi_win_scene_tick(
    game: &mut Win,
    pets: &mut [Pet; 3],
    username: *const u16,
) {
    if game.state == 0 {
        return;
    }
    let scene = &*game.scene;
    if game.state == 1 {
        let mut arrived = true;
        for (i, pet) in pets.iter_mut().enumerate() {
            if member(scene.mask, i) {
                let dx = game.left_pos[i] - pet.x;
                let dy = game.floor_pos - pet.y;
                pet.walking = (dx != 0 || dy != 0) as i32;
                arrived &= pet.walking == 0;
                if dx != 0 {
                    pet.dir = dx.signum();
                }
                pet.x += dx.clamp(-7, 7);
                pet.y += dy.clamp(-5, 5);
            }
        }
        if arrived {
            game.state = 2;
            game.next_beat = game.tick;
        } else if !game.future(game.next_beat) {
            game.stop(pets);
            return;
        }
    }
    if game.state == 2 && !game.future(game.next_beat) {
        for (i, pet) in pets.iter_mut().enumerate() {
            if member(scene.mask, i) {
                pet.clear();
                pet.walking = 0;
            }
        }
        if game.beat < scene.count {
            let i = scene.who[game.beat as usize] as usize;
            let next = scene.who[((game.beat + 1) % scene.count) as usize] as usize;
            let speaker_x = pets[i].x;
            let next_x = pets[next].x;
            if next != i && next_x != speaker_x {
                pets[i].dir = (next_x - speaker_x).signum();
            }
            for (j, listener) in pets.iter_mut().enumerate() {
                if i != j && member(scene.mask, j) {
                    listener.dir = if listener.x < speaker_x { 1 } else { -1 };
                }
            }
            say(
                game,
                &mut pets[i],
                scene.lines[game.beat as usize],
                ptr::null(),
                3800,
                username,
            );
            game.beat += 1;
            game.next_beat = game.delay(3650);
        } else {
            for (i, pet) in pets.iter_mut().enumerate() {
                if member(scene.mask, i) {
                    if scene.action == 2 {
                        pet.pause_to = game.delay(2300);
                    } else {
                        pet.start_hop = game.tick;
                    }
                }
            }
            if scene.action == 1 && member(scene.mask, 1) {
                pets[1].dazed = game.delay(720);
            }
            if scene.action == 3 && member(scene.mask, 2) {
                pets[2].dazed = game.delay(720);
            }
            game.state = 3;
            game.next_beat = game.delay(if scene.action == 2 { 2350 } else { 1000 });
        }
    }
    if game.state == 3 && !game.future(game.next_beat) {
        game.stop(pets);
    }
}

#[no_mangle]
extern "C" fn digi_win_walk(game: &mut Win, pet: &mut Pet, area: Rect) {
    let min_x = area.left + 115;
    let max_x = min_x.max(area.right - 115);
    let lower = (area.top + 195).max(area.bottom - 32);
    let upper = lower.min((area.top + 185).max(area.bottom - 230));
    pet.x += pet.dir * if pet.id == 2 { 1 } else { 2 };
    if pet.x <= min_x || pet.x >= max_x {
        pet.x = bounded(pet.x, min_x, max_x);
        pet.dir = if pet.x == min_x { 1 } else { -1 };
        pet.target_y = upper + game.random((lower - upper + 1) as usize) as i32;
    }
    pet.y += (pet.target_y - pet.y).clamp(-1, 1);
}

#[no_mangle]
extern "C" fn digi_win_drag(pet: &mut Pet, area: Rect, x: i32, y: i32) {
    if (x - pet.origin_x).abs() > 5 || (y - pet.origin_y).abs() > 5 {
        pet.dragging = 1;
    }
    if pet.dragging != 0 {
        pet.clear();
        let next = bounded(x - pet.drag_x, area.left + 40, area.right - 40);
        if next != pet.x {
            pet.dir = (next - pet.x).signum();
        }
        pet.x = next;
        pet.y = bounded(y - pet.drag_y, area.top + 100, area.bottom - 14);
        pet.target_y = pet.y;
    }
}

#[no_mangle]
extern "C" fn digi_win_hop(game: &Win, pet: &mut Pet) -> i32 {
    if pet.start_hop == 0 {
        return 0;
    }
    let elapsed = game.tick.wrapping_sub(pet.start_hop);
    if elapsed >= 495 {
        pet.start_hop = 0;
        return 0;
    }
    if elapsed < 100 {
        return 0;
    }
    let t = elapsed - 100;
    -((4 * 38 * t * (395 - t) / (395 * 395)) as i32)
}

#[no_mangle]
extern "C" fn digi_win_speaking(game: &Win, pet: &Pet) -> i32 {
    game.speaking(pet) as i32
}

#[no_mangle]
extern "C" fn digi_win_portrait(game: &Win, pet: &Pet) -> i32 {
    (game.speaking(pet)
        || (game.state == 2
            && member(game.attention, pet.id as usize)
            && pet.pressed == 0
            && pet.dragging == 0)) as i32
}

#[no_mangle]
extern "C" fn digi_win_random(game: &mut Win, count: i32) -> i32 {
    game.random(count as usize) as i32
}

const WIDTH: usize = 308;
const HEIGHT: usize = 384;

#[repr(C)]
struct Sprite {
    width: i32,
    height: i32,
    pixels: *const u32,
}

#[no_mangle]
unsafe extern "C" fn digi_win_rectangle(
    out: *mut u32,
    x: i32,
    y: i32,
    width: i32,
    height: i32,
    color: u32,
    radius: i32,
) {
    let pixels = std::slice::from_raw_parts_mut(out, WIDTH * HEIGHT);
    for j in y.max(0)..(y + height).min(HEIGHT as i32) {
        let dy = (y + radius - j).max(j - (y + height - radius - 1));
        for i in x.max(0)..(x + width).min(WIDTH as i32) {
            let dx = (x + radius - i).max(i - (x + width - radius - 1));
            if dx <= 0 || dy <= 0 || dx * dx + dy * dy <= radius * radius {
                pixels[j as usize * WIDTH + i as usize] = color;
            }
        }
    }
}

#[no_mangle]
unsafe extern "C" fn digi_win_sprite(
    out: *mut u32,
    sprite: &Sprite,
    top: i32,
    width: i32,
    height: i32,
    mirror: i32,
) {
    let pixels = std::slice::from_raw_parts_mut(out, WIDTH * HEIGHT);
    let source = std::slice::from_raw_parts(sprite.pixels, (sprite.width * sprite.height) as usize);
    for y in 0..height {
        let row = y + top;
        if !(0..HEIGHT as i32).contains(&row) {
            continue;
        }
        let source_row = (y * sprite.height / height * sprite.width) as usize;
        let target_row = row as usize * WIDTH;
        for x in 0..width.min(WIDTH as i32) {
            let origin = x * sprite.width / width;
            let origin = if mirror != 0 {
                sprite.width - 1 - origin
            } else {
                origin
            };
            let pixel = source[source_row + origin as usize];
            if pixel >> 24 != 0 {
                pixels[target_row + x as usize] = pixel;
            }
        }
    }
}
