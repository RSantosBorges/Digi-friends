// Pure movement and encounter placement called by the Plasma applet.
#[no_mangle]
extern "C" fn digi_plasma_meet_x(
    anchor: f64,
    current: f64,
    distance: f64,
    max_x: f64,
    blocked: f64,
) -> f64 {
    let sign = if current >= anchor { 1. } else { -1. };
    let step = sign * distance;
    [
        anchor + step,
        anchor - step,
        anchor + step * 2.,
        anchor - step * 2.,
    ]
    .into_iter()
    .find(|&x| x >= 8. && x <= max_x && (blocked < 0. || (x - blocked).abs() >= 104.))
    .unwrap_or(-1.)
}

#[no_mangle]
extern "C" fn digi_plasma_step(current: f64, target: f64, max_delta: f64) -> f64 {
    current + (target - current).clamp(-max_delta, max_delta)
}

#[no_mangle]
extern "C" fn digi_plasma_pick(count: i32, previous: i32, random: f64) -> i32 {
    if count < 2 {
        return 0;
    }
    if previous < 0 {
        (random * f64::from(count)) as i32
    } else {
        (previous + 1 + (random * f64::from(count - 1)) as i32) % count
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn meeting_uses_other_side_before_second_step() {
        assert_eq!(digi_plasma_meet_x(200., 210., 132., 400., 338.), 68.);
    }

    #[test]
    fn next_line_excludes_previous() {
        for previous in 0..3 {
            for point in [0., 0.5, 0.99] {
                assert_ne!(digi_plasma_pick(3, previous, point), previous);
            }
        }
    }
}
