use crate::content::{localized_catalog, Action, Row, Scene, MASKS};
use crate::{Bag, Random};
use std::ffi::c_char;
use std::ptr;

#[derive(Clone, Copy, Debug, Default)]
struct Point {
    x: f64,
    y: f64,
}

impl Point {
    fn length(self) -> f64 {
        self.x.hypot(self.y)
    }

    fn delta(self, other: Self) -> Self {
        Self {
            x: self.x - other.x,
            y: self.y - other.y,
        }
    }
}

#[derive(Clone, Copy, Debug, Default)]
#[repr(C)]
struct Rect {
    x: i32,
    y: i32,
    width: i32,
    height: i32,
}

impl Rect {
    fn contains(self, p: Point) -> bool {
        f64::from(self.x) <= p.x
            && p.x < f64::from(self.x + self.width)
            && f64::from(self.y) <= p.y
            && p.y < f64::from(self.y + self.height)
    }

    fn intersection(self, other: Self) -> i32 {
        let w = ((self.x + self.width).min(other.x + other.width) - self.x.max(other.x)).max(0);
        let h = ((self.y + self.height).min(other.y + other.height) - self.y.max(other.y)).max(0);
        w * h
    }
}

struct Pet {
    point: Point,
    goal: Point,
    right: bool,
    walking: bool,
    back: bool,
    next_move: f64,
    sit_until: f64,
    hop_from: f64,
    hurt_until: f64,
    visible: bool,
    hit: Rect,
}

impl Default for Pet {
    fn default() -> Self {
        Self {
            point: Point::default(),
            goal: Point::default(),
            right: true,
            walking: false,
            back: false,
            next_move: 0.,
            sit_until: 0.,
            hop_from: -100.,
            hurt_until: 0.,
            visible: true,
            hit: Rect::default(),
        }
    }
}

impl Pet {
    fn jump(&mut self, now: f64) {
        self.back = false;
        self.sit_until = 0.;
        self.hop_from = now;
    }

    fn stop(&mut self, until: f64) {
        self.goal = self.point;
        self.walking = false;
        self.next_move = until;
    }
}

#[derive(Clone, Copy)]
struct Bubble {
    serial: u64,
    who: usize,
    row: &'static Row,
    start: f64,
    end: f64,
    answer: Option<usize>,
}

impl Bubble {
    fn showing(self, now: f64) -> bool {
        self.start <= now && now < self.end
    }

    fn has_offer(self) -> bool {
        self.answer.is_none() && self.row.0.len() == 5
    }
}

struct Encounter {
    group: usize,
    scene: &'static Scene,
    turn: Option<usize>,
    attention: u8,
}

#[derive(Clone, Copy)]
struct Drag {
    who: usize,
    origin: Point,
    offset: Point,
    moved: bool,
}

struct Layer {
    language: i32,
    pets: [Pet; 3],
    random: Random,
    pair_bag: Bag,
    solo_pet_bag: Bag,
    scene_bags: [Bag; 4],
    line_bags: [Bag; 3],
    attention_bags: [Bag; 4],
    time: f64,
    next_scene: f64,
    last_frame: Option<f64>,
    encounter: Option<Encounter>,
    dialogue: Option<Bubble>,
    solo: [Option<Bubble>; 3],
    next_serial: u64,
    drag: Option<Drag>,
    paused: bool,
    hidden: bool,
    width: i32,
    height: i32,
}

impl Layer {
    fn new(seed: u64) -> Self {
        localized_catalog(0);
        Self {
            language: 0,
            pets: Default::default(),
            random: Random::new(seed),
            pair_bag: Bag::default(),
            solo_pet_bag: Bag::default(),
            scene_bags: Default::default(),
            line_bags: Default::default(),
            attention_bags: Default::default(),
            time: 0.,
            next_scene: 7.,
            last_frame: None,
            encounter: None,
            dialogue: None,
            solo: [None; 3],
            next_serial: 0,
            drag: None,
            paused: false,
            hidden: false,
            width: 0,
            height: 0,
        }
    }

    fn mask(&self) -> u8 {
        self.encounter
            .as_ref()
            .map_or(0, |scene| MASKS[scene.group])
    }

    fn limits(width: i32, height: i32, point: Point) -> Point {
        Point {
            x: point.x.min(f64::from(width - 52)).max(52.),
            y: point.y.min(f64::from(height - 56)).max(108.),
        }
    }

    fn resize(&mut self, width: i32, height: i32) -> bool {
        if width < 260 || height < 240 || (width, height) == (self.width, self.height) {
            return false;
        }
        let initial = self.width == 0;
        self.width = width;
        self.height = height;
        for (i, pet) in self.pets.iter_mut().enumerate() {
            if initial {
                pet.point = Point {
                    x: f64::from(width) * (0.23 + i as f64 * 0.255),
                    y: f64::from(height) * (0.80 + (i % 2) as f64 * 0.07),
                };
                pet.goal = pet.point;
            }
            pet.point = Self::limits(width, height, pet.point);
            pet.goal = Self::limits(width, height, pet.goal);
        }
        if initial {
            self.next_scene = self.time + 7.;
        }
        initial
    }

    fn end_scene(&mut self) {
        let mask = self.mask();
        for (i, pet) in self.pets.iter_mut().enumerate() {
            if mask & (1 << i) != 0 {
                pet.stop(self.time + self.random.between(1., 3.));
            }
        }
        self.encounter = None;
        self.dialogue = None;
        self.next_scene = self.time + self.random.between(15., 25.);
    }

    fn clear(&mut self) {
        self.end_scene();
        self.solo.fill(None);
        self.drag = None;
        for pet in &mut self.pets {
            pet.stop(self.time + self.random.between(1., 3.));
        }
    }

    fn set_pet(&mut self, who: usize, visible: bool) {
        self.pets[who].visible = visible;
        if !visible {
            if self.mask() & (1 << who) != 0 {
                self.end_scene();
            }
            if self.drag.is_some_and(|drag| drag.who == who) {
                self.drag = None;
            }
            self.solo[who] = None;
        }
    }

    fn can_start_scene(&self, group: usize) -> bool {
        self.width != 0
            && MASKS.get(group).is_some_and(|mask| {
                self.pets.iter().enumerate().all(|(i, pet)| {
                    mask & (1 << i) == 0 || pet.visible
                })
            })
    }

    fn start_scene(&mut self, group: usize, forced_index: Option<usize>) -> bool {
        if !self.can_start_scene(group) {
            return false;
        }
        let mask = MASKS[group];
        let mut members = [0; 3];
        let mut count = 0;
        for i in 0..3 {
            if mask & (1 << i) != 0 {
                members[count] = i;
                count += 1;
            }
        }
        let group_members = &mut members[..count];
        let pool = &localized_catalog(self.language).scenes[group];
        let pick = forced_index
            .unwrap_or_else(|| self.scene_bags[group].pool(pool.len(), &mut self.random));
        let options = (0..8)
            .filter(|&choice| choice & mask == choice)
            .fold(0, |all, choice| all | (1 << choice));
        let attention = self.attention_bags[group]
            .pick(options, &mut self.random)
            .unwrap() as u8;
        self.encounter = Some(Encounter {
            group,
            scene: &pool[pick],
            turn: None,
            attention,
        });
        group_members.sort_by(|&a, &b| self.pets[a].point.x.total_cmp(&self.pets[b].point.x));
        let count_f = count as f64;
        let gap = 222f64.min(f64::from(self.width - 230) / (count_f - 1.));
        let margin = 115. + gap * (count_f - 1.) / 2.;
        let center = (group_members
            .iter()
            .map(|&i| self.pets[i].point.x)
            .sum::<f64>()
            / count_f)
            .min(f64::from(self.width) - margin)
            .max(margin);
        let ground = group_members
            .iter()
            .map(|&i| self.pets[i].point.y)
            .sum::<f64>()
            / count_f;
        for (rank, &i) in group_members.iter().enumerate() {
            self.solo[i] = None;
            let pet = &mut self.pets[i];
            pet.goal = Self::limits(
                self.width,
                self.height,
                Point {
                    x: center + (rank as f64 - (count_f - 1.) / 2.) * gap,
                    y: ground,
                },
            );
            pet.back = false;
            pet.sit_until = 0.;
            pet.hurt_until = 0.;
        }
        true
    }

    fn speak(
        &mut self,
        who: usize,
        row: &'static Row,
        dialogue: bool,
        delay: f64,
        answer: Option<usize>,
    ) {
        let pet = &mut self.pets[who];
        pet.back = false;
        pet.sit_until = 0.;
        pet.walking = false;
        let duration = if dialogue {
            (2. + row.0[0].as_c_str().to_str().unwrap().chars().count() as f64 / 26.)
                .clamp(2.9, 5.4)
        } else if answer.is_none() && row.0.len() > 1 {
            11.
        } else {
            5.2
        };
        self.next_serial = self.next_serial.wrapping_add(1);
        let bubble = Bubble {
            serial: self.next_serial,
            who,
            row,
            start: self.time + delay,
            end: self.time + delay + duration,
            answer,
        };
        if dialogue {
            self.dialogue = Some(bubble);
        } else {
            self.solo[who] = Some(bubble);
        }
    }

    fn select_solo(&mut self, who: usize, jump: bool) {
        if self.mask() & (1 << who) != 0 {
            self.end_scene();
        }
        self.pets[who].stop(self.time + self.random.between(1., 3.));
        let pool = &localized_catalog(self.language).solo[who];
        let index = self.line_bags[who].pool(pool.len(), &mut self.random);
        if jump {
            self.pets[who].jump(self.time);
        }
        self.speak(who, &pool[index], false, if jump { 0.63 } else { 0. }, None);
    }

    fn dialogue_step(&mut self) {
        let mask = self.mask();
        let Some(encounter) = self.encounter.as_mut() else {
            return;
        };
        if encounter.turn.is_none()
            && self
                .pets
                .iter()
                .enumerate()
                .any(|(i, pet)| mask & (1 << i) != 0 && pet.point.delta(pet.goal).length() > 1.)
        {
            return;
        }
        let turn = encounter.turn.map_or(0, |index| index + 1);
        if let Some(line) = encounter.scene.turns.get(turn) {
            encounter.turn = Some(turn);
            let speaker = self.pets[line.0].point.x;
            let mut closest = f64::INFINITY;
            let mut speaker_right = false;
            for (i, pet) in self.pets.iter_mut().enumerate() {
                if mask & (1 << i) != 0 && i != line.0 {
                    let listener = pet.point.x;
                    pet.right = listener < speaker;
                    if (listener - speaker).abs() < closest {
                        closest = (listener - speaker).abs();
                        speaker_right = speaker < listener;
                    }
                }
            }
            self.pets[line.0].right = speaker_right;
            self.speak(line.0, &line.1, true, 0., None);
        } else {
            let action = encounter.scene.action;
            self.end_scene();
            for (i, pet) in self.pets.iter_mut().enumerate() {
                if mask & (1 << i) == 0 {
                    continue;
                }
                match action {
                    Action::Sit | Action::Rest => {
                        pet.sit_until = self.time + self.random.between(2., 4.);
                        pet.next_move = pet.sit_until;
                    }
                    Action::Hop | Action::Bump | Action::Roar => {
                        pet.jump(self.time);
                        pet.next_move = self.time + 0.86;
                        if matches!(action, Action::Bump) && i == 1
                            || matches!(action, Action::Roar) && i == 2
                        {
                            pet.hurt_until = self.time + 0.9;
                        }
                    }
                }
            }
        }
    }

    fn tick(&mut self, now: f64) -> bool {
        if self.width == 0 || self.paused || self.hidden {
            self.last_frame = None;
            return false;
        }
        let elapsed = self.last_frame.map_or(0.04, |previous| now - previous);
        if elapsed < 0.039 {
            return false;
        }
        let dt = elapsed.min(0.08);
        self.last_frame = Some(now);
        self.time += dt;
        if self.dialogue.is_some_and(|bubble| self.time >= bubble.end) {
            self.dialogue = None;
        }
        for bubble in &mut self.solo {
            if bubble.is_some_and(|bubble| self.time >= bubble.end) {
                *bubble = None;
            }
        }
        if self.drag.is_none() && self.dialogue.is_none() && self.encounter.is_some() {
            self.dialogue_step();
        }
        if self.drag.is_none()
            && self.solo.iter().all(Option::is_none)
            && self.encounter.is_none()
            && self.time >= self.next_scene
        {
            let visible = self
                .pets
                .iter()
                .enumerate()
                .filter(|(_, pet)| pet.visible)
                .fold(0u8, |mask, (i, _)| mask | (1 << i));
            let pairs = MASKS[..3]
                .iter()
                .enumerate()
                .filter(|(_, &mask)| visible & mask == mask)
                .fold(0, |all, (i, _)| all | (1 << i));
            self.next_scene = self.time + self.random.between(15., 28.);
            let chance = self.random.fraction();
            if pairs != 0 && chance < 0.85 {
                let group = if visible == 7 && chance < 0.11 {
                    3
                } else {
                    self.pair_bag.pick(pairs, &mut self.random).unwrap()
                };
                self.start_scene(group, None);
            } else if let Some(i) = self.solo_pet_bag.pick(visible.into(), &mut self.random) {
                self.select_solo(i, false);
            }
        }

        let mask = self.mask();
        let talking = self.dialogue.map(|bubble| bubble.who);
        let started = self
            .encounter
            .as_ref()
            .is_some_and(|scene| scene.turn.is_some());
        for (i, pet) in self.pets.iter_mut().enumerate() {
            if !pet.visible {
                continue;
            }
            let member = mask & (1 << i) != 0;
            if self.drag.is_some_and(|drag| drag.who == i)
                || talking == Some(i)
                || self.solo[i].is_some()
                || pet.sit_until > self.time
                || self.time - pet.hop_from < 0.68
                || member && started
            {
                pet.walking = false;
                continue;
            }
            let mut direction = pet.goal.delta(pet.point);
            let mut distance = direction.length();
            if distance <= 1. && !member && self.time >= pet.next_move {
                if self.random.fraction() < 0.22 {
                    pet.sit_until = self.time + self.random.between(2., 5.);
                    pet.next_move = pet.sit_until;
                    pet.walking = false;
                    continue;
                }
                pet.goal = Self::limits(
                    self.width,
                    self.height,
                    Point {
                        x: pet.point.x + self.random.between(-180., 180.),
                        y: pet.point.y + self.random.between(-44., 44.),
                    },
                );
                pet.goal.y = pet.goal.y.max(f64::from(self.height) * 0.61);
                pet.next_move = self.time + self.random.between(3., 6.);
                pet.back = self.random.fraction() < 0.035;
                direction = pet.goal.delta(pet.point);
                distance = direction.length();
            }
            pet.walking = distance > 1.;
            if direction.x.abs() > 0.9 {
                pet.right = direction.x > 0.;
            }
            if pet.walking {
                let speed = if member { 126. } else { [45., 58., 37.][i] };
                let amount = (speed * dt / distance).min(1.);
                pet.point.x += direction.x * amount;
                pet.point.y += direction.y * amount;
            }
        }
        true
    }

    fn frame(&self, i: usize) -> PetView {
        let pet = &self.pets[i];
        let bubble = self.dialogue.filter(|line| line.who == i).or(self.solo[i]);
        let delay = self.time - pet.hop_from;
        let pressed = self.drag.filter(|drag| drag.who == i);
        let moved = pressed.is_some_and(|drag| drag.moved);
        let mut lift = if (0.14..0.62).contains(&delay) {
            ((delay - 0.14) / 0.48 * std::f64::consts::PI).sin() * 22.
        } else {
            0.
        };
        if moved {
            lift = 8. + 5. * (self.time * 12.).sin();
        }
        let talk = bubble.filter(|line| line.showing(self.time));
        let listening = self
            .encounter
            .as_ref()
            .is_some_and(|scene| scene.turn.is_some() && scene.attention & (1 << i) != 0);
        let portrait = talk
            .map(|line| ((self.time - line.start) / 0.184) as i32 % 3)
            .or(if listening { Some(0) } else { None });
        let step = (self.time / 0.14) as i32 % 2;
        let (frame, scale) = if pressed.is_none() && portrait.is_some() {
            (15 + portrait.unwrap(), 2.)
        } else if i != 0 && pet.hurt_until > self.time && delay >= 0.14 {
            (19, 1.25)
        } else if pressed.is_some() && !moved || delay < 0.14 {
            (12, 3.)
        } else if moved || delay < 0.62 {
            (13, 3.)
        } else if pet.sit_until > self.time {
            (14, 3.)
        } else if i == 0 {
            (
                if pet.back {
                    if pet.walking {
                        if pet.right {
                            9 + step
                        } else {
                            7 + step
                        }
                    } else if pet.right {
                        11
                    } else {
                        6
                    }
                } else if pet.walking {
                    if pet.right {
                        3 + step
                    } else {
                        1 + step
                    }
                } else if pet.right {
                    5
                } else {
                    0
                },
                3.,
            )
        } else if pet.back {
            (
                6 + if pet.right { 3 } else { 0 } + if pet.walking { 1 + step } else { 0 },
                3.,
            )
        } else {
            let n = if pet.walking { 1 + step } else { 0 };
            (if pet.right { 5 - n } else { n }, 3.)
        };
        PetView {
            x: pet.point.x,
            y: pet.point.y,
            scale,
            lift,
            frame,
            visible: pet.visible as i32,
        }
    }

    fn press(&mut self, point: Point) -> bool {
        if self.paused {
            return false;
        }
        let mut sorted = [0, 1, 2];
        sorted.sort_by(|&a, &b| self.pets[b].point.y.total_cmp(&self.pets[a].point.y));
        for i in sorted {
            if self.pets[i].visible && self.pets[i].hit.contains(point) {
                if self.mask() & (1 << i) != 0 {
                    self.end_scene();
                }
                self.solo[i] = None;
                let pet = &mut self.pets[i];
                pet.stop(self.time + self.random.between(1., 3.));
                pet.back = false;
                pet.sit_until = 0.;
                pet.hurt_until = 0.;
                self.drag = Some(Drag {
                    who: i,
                    origin: point,
                    offset: pet.point.delta(point),
                    moved: false,
                });
                return true;
            }
        }
        false
    }
}

#[repr(C)]
#[derive(Default)]
struct PetView {
    x: f64,
    y: f64,
    scale: f64,
    lift: f64,
    frame: i32,
    visible: i32,
}

#[repr(C)]
struct BubbleView {
    serial: u64,
    who: usize,
    text: *const c_char,
    first: *const c_char,
    second: *const c_char,
}

impl From<Bubble> for BubbleView {
    fn from(bubble: Bubble) -> Self {
        let row = &bubble.row.0;
        let offered = bubble.has_offer();
        Self {
            serial: bubble.serial,
            who: bubble.who,
            text: row[bubble.answer.unwrap_or(0)].as_ptr(),
            first: if offered {
                row[1].as_ptr()
            } else {
                ptr::null()
            },
            second: if offered {
                row[2].as_ptr()
            } else {
                ptr::null()
            },
        }
    }
}

#[repr(C)]
struct View {
    pets: [PetView; 3],
    bubbles: [BubbleView; 4],
    count: usize,
}

#[no_mangle]
extern "C" fn digi_layer_new(seed: u64) -> *mut Layer {
    Box::into_raw(Box::new(Layer::new(seed)))
}

#[no_mangle]
unsafe extern "C" fn digi_layer_free(layer: *mut Layer) {
    if !layer.is_null() {
        drop(Box::from_raw(layer));
    }
}

#[no_mangle]
extern "C" fn digi_layer_resize(layer: &mut Layer, width: i32, height: i32) -> bool {
    layer.resize(width, height)
}

#[no_mangle]
extern "C" fn digi_layer_tick(layer: &mut Layer, now: f64) -> bool {
    layer.tick(now)
}

#[no_mangle]
extern "C" fn digi_layer_pause(layer: &mut Layer) -> bool {
    layer.paused = !layer.paused;
    if layer.paused {
        layer.clear();
    }
    layer.last_frame = None;
    layer.paused
}

#[no_mangle]
extern "C" fn digi_layer_hide(layer: &mut Layer) -> bool {
    layer.hidden = !layer.hidden;
    if layer.hidden {
        layer.clear();
    } else {
        layer.next_scene = layer.time + 7.;
    }
    layer.last_frame = None;
    layer.hidden
}

#[no_mangle]
extern "C" fn digi_layer_language(layer: &mut Layer, language: i32) -> bool {
    if !(0..=2).contains(&language) {
        return false;
    }
    if language != layer.language {
        localized_catalog(language);
        if layer.encounter.is_some() {
            layer.end_scene();
        }
        layer.solo.fill(None);
        layer.scene_bags = Default::default();
        layer.line_bags = Default::default();
        layer.language = language;
    }
    true
}

#[no_mangle]
extern "C" fn digi_layer_pet(layer: &mut Layer, who: usize, visible: bool) {
    if who < 3 {
        layer.set_pet(who, visible);
    }
}

#[no_mangle]
extern "C" fn digi_layer_invite(layer: &mut Layer, group: usize) -> bool {
    if !layer.can_start_scene(group) {
        return false;
    }
    layer.end_scene();
    layer.start_scene(group, None)
}

#[no_mangle]
extern "C" fn digi_layer_view(layer: &Layer, out: &mut View) {
    out.count = 0;
    out.pets = std::array::from_fn(|i| layer.frame(i));
    for bubble in layer.dialogue.iter().chain(layer.solo.iter().flatten()) {
        if layer.pets[bubble.who].visible && bubble.showing(layer.time) {
            out.bubbles[out.count] = (*bubble).into();
            out.count += 1;
        }
    }
}

#[no_mangle]
extern "C" fn digi_layer_hit(layer: &mut Layer, who: usize, bounds: Rect) {
    if who < 3 {
        layer.pets[who].hit = bounds;
    }
}

#[no_mangle]
extern "C" fn digi_layer_answer(layer: &mut Layer, who: usize, serial: u64, choice: usize) -> bool {
    if layer.paused || who >= 3 || choice >= 2 {
        return false;
    }
    match layer.solo[who] {
        Some(bubble)
            if bubble.serial == serial && bubble.has_offer() && bubble.showing(layer.time) =>
        {
            layer.speak(who, bubble.row, false, 0., Some(3 + choice));
            true
        }
        _ => false,
    }
}

#[no_mangle]
extern "C" fn digi_layer_press(layer: &mut Layer, x: f64, y: f64) -> bool {
    layer.press(Point { x, y })
}

#[no_mangle]
extern "C" fn digi_layer_motion(layer: &mut Layer, x: f64, y: f64) -> bool {
    let Some(drag) = &mut layer.drag else {
        return false;
    };
    let point = Point { x, y };
    if drag.moved || point.delta(drag.origin).length() > 5. {
        let pet = &mut layer.pets[drag.who];
        let target = Point {
            x: x + drag.offset.x,
            y: y + drag.offset.y,
        };
        pet.point = Layer::limits(layer.width, layer.height, target);
        pet.goal = pet.point;
        drag.moved = true;
    }
    true
}

#[no_mangle]
extern "C" fn digi_layer_release(layer: &mut Layer) -> bool {
    let Some(drag) = layer.drag.take() else {
        return false;
    };
    if drag.moved {
        layer.pets[drag.who].stop(layer.time + 2.4);
    } else {
        layer.select_solo(drag.who, true);
    }
    true
}

#[no_mangle]
extern "C" fn digi_layer_activity(layer: &Layer) -> i32 {
    layer.mask().into()
}

#[no_mangle]
unsafe extern "C" fn digi_layer_card(
    width: i32,
    height: i32,
    card_width: i32,
    card_height: i32,
    sprite: Rect,
    occupied: *const Rect,
    len: usize,
    out: &mut Rect,
) {
    let occupied = std::slice::from_raw_parts(occupied, len.min(6));
    let center = sprite.x + (sprite.width - card_width).div_euclid(2);
    let above = sprite.y - card_height - 10;
    let below = sprite.y + sprite.height + 10;
    let anchor = if above >= 8 { above } else { below };
    let max_x = (width - card_width - 8).max(8);
    let max_y = (height - card_height - 8).max(8);
    let mut xs = [0; 15];
    let mut ys = [0; 16];
    xs[..3].copy_from_slice(&[center, 8, max_x]);
    ys[..4].copy_from_slice(&[above, below, 8, max_y]);
    for (i, rect) in occupied.iter().enumerate() {
        xs[3 + i * 2] = rect.x - card_width - 12;
        xs[4 + i * 2] = rect.x + rect.width + 12;
        ys[4 + i * 2] = rect.y - card_height - 12;
        ys[5 + i * 2] = rect.y + rect.height + 12;
    }
    let mut best = (i32::MAX, i32::MAX, i32::MAX, i32::MAX);
    for &x in &xs[..3 + occupied.len() * 2] {
        let x = x.clamp(8, max_x);
        for &y in &ys[..4 + occupied.len() * 2] {
            let y = y.clamp(8, max_y);
            let candidate = Rect {
                x: x - 3,
                y: y - 3,
                width: card_width + 9,
                height: card_height + 10,
            };
            let overlap = occupied
                .iter()
                .map(|&rect| candidate.intersection(rect))
                .sum();
            let cost = (overlap, (x - center).abs() + (y - anchor).abs(), y, x);
            if cost < best {
                best = cost;
            }
        }
    }
    *out = Rect {
        x: best.3,
        y: best.2,
        width: card_width,
        height: card_height,
    };
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::content::catalog;

    #[test]
    fn all_encounters_walk_speak_and_complete() {
        for language in 0..=2 {
            let mut layer = Layer::new(13);
            layer.resize(1280, 720);
            assert!(digi_layer_language(&mut layer, language));
            for (group, pool) in localized_catalog(language).scenes.iter().enumerate() {
                for index in 0..pool.len() {
                    layer.clear();
                    assert!(layer.start_scene(group, Some(index)));
                    let mut speakers = 0;
                    for frame in 0..3500 {
                        let now = layer.last_frame.unwrap_or(0.) + 0.04;
                        assert!(layer.tick(now));
                        if let Some(line) = layer.dialogue {
                            speakers |= 1 << line.who;
                        }
                        if layer.encounter.is_none() {
                            assert!(frame > 0);
                            break;
                        }
                    }
                    assert_eq!(speakers, MASKS[group]);
                    assert!(layer.encounter.is_none());
                }
            }
        }
    }

    #[test]
    fn rejected_invites_preserve_an_encounter_and_a_valid_invite_replaces_it() {
        let mut layer = Layer::new(13);
        assert!(!digi_layer_invite(&mut layer, 0));
        assert_eq!(layer.next_scene, 7.);
        layer.resize(1280, 720);
        digi_layer_pet(&mut layer, 2, false);
        assert!(layer.start_scene(0, Some(0)));

        let row = &localized_catalog(0).scenes[0][0].turns[0].1;
        layer.speak(0, row, true, 0., None);
        let serial = layer.dialogue.unwrap().serial;
        let next_scene = layer.next_scene;
        let random = layer.random.0;

        for group in [1, 2, 3, MASKS.len(), usize::MAX] {
            assert!(!digi_layer_invite(&mut layer, group));
            assert_eq!(layer.mask(), 3);
            assert_eq!(layer.dialogue.unwrap().serial, serial);
            assert_eq!(layer.next_scene, next_scene);
            assert_eq!(layer.random.0, random);
        }

        digi_layer_pet(&mut layer, 2, true);
        assert!(digi_layer_invite(&mut layer, 1));
        assert_eq!(layer.mask(), 5);
        assert!(layer.dialogue.is_none());
    }

    #[test]
    fn changing_language_ends_old_dialogue_without_resetting_pets() {
        let mut layer = Layer::new(62);
        layer.resize(1280, 720);
        assert!(layer.start_scene(0, Some(0)));
        layer.select_solo(2, false);
        let old_serial = layer.solo[2].unwrap().serial;
        let position = layer.pets[2].point;
        layer.pets[1].visible = false;
        assert!(!digi_layer_language(&mut layer, 99));
        assert!(layer.encounter.is_some());

        assert!(digi_layer_language(&mut layer, 1));
        assert!(layer.encounter.is_none() && layer.solo.iter().all(Option::is_none));
        assert_eq!(layer.pets[2].point.x, position.x);
        assert_eq!(layer.pets[2].point.y, position.y);
        assert!(!layer.pets[1].visible);
        assert!(!digi_layer_answer(&mut layer, 2, old_serial, 0));
        layer.select_solo(2, false);
        let english = layer.solo[2].unwrap().row;
        assert!(localized_catalog(1).solo[2]
            .iter()
            .any(|row| ptr::eq(row, english)));

        assert!(digi_layer_language(&mut layer, 2));
        assert!(layer.start_scene(1, Some(0)));
        assert!(ptr::eq(
            layer.encounter.as_ref().unwrap().scene,
            &localized_catalog(2).scenes[1][0],
        ));
    }

    #[test]
    fn solo_responses_do_not_erase_other_bubbles() {
        let mut layer = Layer::new(99);
        layer.resize(1280, 720);
        let row = catalog().solo[0]
            .iter()
            .find(|row| row.0.len() == 5)
            .unwrap();
        for who in 0..3 {
            layer.speak(who, row, false, 0., None);
        }
        let serial = layer.solo[2].unwrap().serial;
        assert!(digi_layer_answer(&mut layer, 2, serial, 1));
        assert!(!digi_layer_answer(&mut layer, 2, serial, 1));
        assert_eq!(layer.solo[2].unwrap().answer, Some(4));
        assert!(layer.solo[..2]
            .iter()
            .all(|bubble| bubble.unwrap().has_offer()));
        layer.end_scene();
        assert!(layer.solo.iter().all(Option::is_some));
        digi_layer_pause(&mut layer);
        assert!(layer.solo.iter().all(Option::is_none));
    }
}
