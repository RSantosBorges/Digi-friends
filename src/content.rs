use serde::Deserialize;
use std::ffi::CString;
use std::sync::OnceLock;

pub(crate) const MASKS: [u8; 4] = [3, 5, 6, 7];

pub(crate) struct Row(pub(crate) Vec<CString>);
pub(crate) struct Turn(pub(crate) usize, pub(crate) Row);
pub(crate) struct Scene {
    pub(crate) turns: Vec<Turn>,
    pub(crate) action: Action,
}
pub(crate) struct Catalog {
    pub(crate) solo: [Vec<Row>; 3],
    pub(crate) scenes: [Vec<Scene>; 4],
}

#[derive(Clone, Copy, Deserialize)]
#[serde(rename_all = "lowercase")]
pub(crate) enum Action {
    Hop,
    Bump,
    Sit,
    Rest,
    Roar,
}

#[derive(Deserialize)]
struct RawScene {
    turns: Vec<(usize, String)>,
    action: Action,
}

#[derive(Deserialize)]
struct RawCatalog {
    solo: [Vec<Vec<String>>; 3],
    #[serde(rename = "0-1")]
    lopmon_veemon: Vec<RawScene>,
    #[serde(rename = "0-2")]
    lopmon_growlmon: Vec<RawScene>,
    #[serde(rename = "1-2")]
    veemon_growlmon: Vec<RawScene>,
    #[serde(rename = "0-1-2")]
    trio: Vec<RawScene>,
}

fn text(value: String) -> CString {
    CString::new(value).expect("dialogue text must not contain a nul")
}

fn from_source(source: &str) -> Catalog {
    let raw: RawCatalog = serde_json::from_str(source).expect("invalid dialogue catalogue");
    let solo = raw.solo.map(|rows| {
        rows.into_iter()
            .map(|row| {
                assert!(row.len() == 1 || row.len() == 5);
                Row(row.into_iter().map(text).collect())
            })
            .collect()
    });
    let scenes = [
        raw.lopmon_veemon,
        raw.lopmon_growlmon,
        raw.veemon_growlmon,
        raw.trio,
    ]
    .map(|group| {
        group
            .into_iter()
            .map(|scene| Scene {
                turns: scene
                    .turns
                    .into_iter()
                    .map(|(actor, line)| {
                        assert!(actor < 3);
                        Turn(actor, Row(vec![text(line)]))
                    })
                    .collect(),
                action: scene.action,
            })
            .collect()
    });
    Catalog { solo, scenes }
}

fn validated(edition: Catalog) -> Catalog {
    assert!(edition.solo.iter().all(|pool| (1..=128).contains(&pool.len())));
    for (pool, mask) in edition.scenes.iter().zip(MASKS) {
        assert!((1..=128).contains(&pool.len()));
        assert!(pool.iter().all(|scene| {
            (2..=3).contains(&scene.turns.len())
                && scene
                    .turns
                    .iter()
                    .fold(0, |members, turn| members | (1 << turn.0))
                    == mask
        }));
    }
    edition
}

pub(crate) fn catalog() -> &'static Catalog {
    static STORE: OnceLock<Catalog> = OnceLock::new();
    STORE.get_or_init(|| {
        let mut edition = from_source(include_str!("../content/legado.json"));
        let new = from_source(include_str!("../content/novas.json"));
        for (pool, extra) in edition.solo.iter_mut().zip(new.solo) {
            pool.extend(extra);
        }
        for (pool, extra) in edition.scenes.iter_mut().zip(new.scenes) {
            pool.extend(extra);
        }
        validated(edition)
    })
}

pub(crate) fn localized_catalog(language: i32) -> &'static Catalog {
    static ENGLISH: OnceLock<Catalog> = OnceLock::new();
    static SPANISH: OnceLock<Catalog> = OnceLock::new();
    match language {
        1 => ENGLISH.get_or_init(|| validated(from_source(include_str!("../content/en.json")))),
        2 => SPANISH.get_or_init(|| validated(from_source(include_str!("../content/es.json")))),
        _ => catalog(),
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn unknown_languages_use_portuguese_and_adaptations_are_distinct() {
        assert!(std::ptr::eq(localized_catalog(-1), catalog()));
        assert!(std::ptr::eq(localized_catalog(3), catalog()));
        let english = localized_catalog(1);
        let spanish = localized_catalog(2);
        for i in 0..3 {
            assert_ne!(english.solo[i][0].0, spanish.solo[i][0].0);
        }
        for i in 0..4 {
            assert_ne!(english.scenes[i][0].turns[0].1 .0, spanish.scenes[i][0].turns[0].1 .0);
        }
    }

    #[test]
    fn old_lines_remain_in_order() {
        let previous = from_source(include_str!("../content/legado.json"));
        let edition = catalog();
        for (old, new) in previous.solo.iter().zip(&edition.solo) {
            assert_eq!(new.len(), old.len() + 2);
            for (old, new) in old.iter().zip(new) {
                assert_eq!(old.0, new.0);
            }
        }
        for (old, new) in previous.scenes.iter().zip(&edition.scenes) {
            assert_eq!(new.len(), old.len() + 2);
            for (old, new) in old.iter().zip(new) {
                assert_eq!(old.turns.len(), new.turns.len());
                for (old, new) in old.turns.iter().zip(&new.turns) {
                    assert_eq!(old.0, new.0);
                    assert_eq!(old.1 .0, new.1 .0);
                }
            }
        }
    }
}
