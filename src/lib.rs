mod content;
#[path = "../linux/cosmic/engine.rs"]
mod layer;
#[path = "../windows/src/engine.rs"]
mod windows;

#[derive(Clone, Copy)]
struct Random(u64);

impl Random {
    fn new(seed: u64) -> Self {
        Self(seed.max(1))
    }

    fn next(&mut self) -> u64 {
        let mut x = self.0;
        x ^= x << 13;
        x ^= x >> 7;
        x ^= x << 17;
        self.0 = x;
        x
    }

    fn index(&mut self, n: usize) -> usize {
        debug_assert!(n > 0);
        (self.next() % n as u64) as usize
    }

    fn fraction(&mut self) -> f64 {
        (self.next() >> 11) as f64 / (1u64 << 53) as f64
    }

    fn between(&mut self, start: f64, end: f64) -> f64 {
        start + (end - start) * self.fraction()
    }
}

#[derive(Default)]
struct Bag {
    remaining: u128,
    previous: Option<usize>,
}

impl Bag {
    fn pick(&mut self, allowed: u128, random: &mut Random) -> Option<usize> {
        self.remaining &= allowed;
        if self.remaining == 0 {
            self.remaining = allowed;
            if allowed == 0 {
                return None;
            }
        }
        let mut choices = self.remaining;
        if choices == allowed && choices.count_ones() > 1 {
            if let Some(previous) = self.previous {
                choices &= !(1 << previous);
            }
        }
        for _ in 0..random.index(choices.count_ones() as usize) {
            choices &= choices - 1;
        }
        let index = choices.trailing_zeros() as usize;
        self.remaining &= !(1 << index);
        self.previous = Some(index);
        Some(index)
    }

    fn pool(&mut self, len: usize, random: &mut Random) -> usize {
        let mask = if len >= 128 {
            u128::MAX
        } else {
            (1u128 << len) - 1
        };
        self.pick(mask, random)
            .expect("a validated pool has at least one entry")
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn bag_cycles_have_no_immediate_repeat() {
        let mut random = Random::new(2);
        let mut bag = Bag::default();
        let mut previous = None;
        for _ in 0..20 {
            let mut seen = 0;
            for _ in 0..3 {
                let next = bag.pool(3, &mut random);
                assert_ne!(Some(next), previous);
                seen |= 1 << next;
                previous = Some(next);
            }
            assert_eq!(seen, 7);
        }
    }
}

#[path = "../linux/kde/engine.rs"]
mod plasma;
