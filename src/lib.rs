//! Pure, no_std constraints for Athena. No MMIO, allocation or boot entry.
//! Passing a check only shows consistency of the supplied facts.
#![no_std]
#![forbid(unsafe_code)]

/// Half-open physical extent. All arithmetic rejects overflow.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub struct Span {
    start: u64,
    end: u64,
}

impl Span {
    pub const fn bounds(start: u64, end: u64) -> Option<Self> {
        if start < end {
            Some(Self { start, end })
        } else {
            None
        }
    }
    pub fn sized(base: u64, size: u64) -> Option<Self> {
        Self::bounds(base, base.checked_add(size)?)
    }
    pub const fn start(self) -> u64 {
        self.start
    }
    pub const fn end(self) -> u64 {
        self.end
    }
    pub const fn bytes(self) -> u64 {
        self.end - self.start
    }
    pub const fn contains(self, b: Self) -> bool {
        self.start <= b.start && b.end <= self.end
    }
    pub const fn overlaps(self, b: Self) -> bool {
        self.start < b.end && b.start < self.end
    }
}

/// A lab hypothesis only. This is not a memory reservation.
pub const LAB_WINDOW: Span = Span {
    start: 0xa400_0000,
    end: 0xe400_0000,
};
pub const GRANULE: u64 = 16384;
pub const TIMER_HZ: u32 = 19_200_000;
pub const WIDTH: u32 = 1080;
pub const HEIGHT: u32 = 1620;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum MapError {
    Unaligned,
    MissingMap,
    OutsideBank,
    Reserved(Span),
    LiveInput(Span),
}

/// Require containment within one observed RAM bank. Check reserved ranges
/// and live inputs independently. Absence of overlap cannot prove ownership.
pub fn check_window(
    candidate: Span,
    banks: &[Span],
    reserved: &[Span],
    live: &[Span],
) -> Result<(), MapError> {
    if candidate.start % GRANULE != 0 || candidate.end % GRANULE != 0 {
        return Err(MapError::Unaligned);
    }
    if banks.is_empty() || reserved.is_empty() {
        return Err(MapError::MissingMap);
    }
    if !banks.iter().any(|b| b.contains(candidate)) {
        return Err(MapError::OutsideBank);
    }
    if let Some(r) = reserved.iter().find(|s| s.overlaps(candidate)) {
        return Err(MapError::Reserved(*r));
    }
    if let Some(r) = live.iter().find(|s| s.overlaps(candidate)) {
        return Err(MapError::LiveInput(*r));
    }
    Ok(())
}

/// The 16 KiB bring-up profile targets only the four Gold affinities.
/// MMFR0.TGran16 = 0 means unsupported. Reject unrecognized encodings.
pub const fn gold_16k(affinity: u32, mmfr0: u64) -> bool {
    matches!(affinity, 0x100..=0x103) && matches!((mmfr0 >> 20) & 0xf, 1 | 2)
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum FrameError {
    Geometry,
    Pitch,
    Bounds,
    OverlapsGuest,
}

/// Validate an *observed* packed 32-bit surface. Stride may include padding.
/// The caller supplies a separately established splash allocation.
pub fn surface(
    base: u64,
    width: u32,
    height: u32,
    stride: u32,
    allocation: Span,
    guest: Span,
) -> Result<Span, FrameError> {
    if width != WIDTH || height != HEIGHT {
        return Err(FrameError::Geometry);
    }
    if stride < width * 4 || stride % 4 != 0 || base % 4 != 0 {
        return Err(FrameError::Pitch);
    }
    let frame =
        Span::sized(base, u64::from(stride) * u64::from(height)).ok_or(FrameError::Bounds)?;
    if !allocation.contains(frame) {
        return Err(FrameError::Bounds);
    }
    if guest.overlaps(frame) {
        return Err(FrameError::OverlapsGuest);
    }
    Ok(frame)
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum Input {
    Screen,
    CapacitiveKeys,
    MechanicalKeys,
    SideKeys,
    Power,
    Navigation,
}

/// Candidate wiring from the Athena device source. No bus probing.
/// Confirm the panel variant and binding before using a transport.
pub const fn i2c_role(controller: u32, addr: u8) -> Option<Input> {
    match (controller, addr) {
        (0x0c17_8000, 0x70) => Some(Input::Screen),
        (0x0c17_5000, 0x20) => Some(Input::CapacitiveKeys),
        (0x0c17_5000, 0x40) => Some(Input::MechanicalKeys),
        _ => None,
    }
}

/// Android input identity. Do not rely on event numbers or the DIRECT flag.
pub fn input_role(name: &str) -> Option<Input> {
    match name {
        "synaptics_dsx_2" => Some(Input::Screen),
        "touch_keypad" => Some(Input::CapacitiveKeys),
        "stmpe_keypad" => Some(Input::MechanicalKeys),
        "gpio-keys" => Some(Input::SideKeys),
        "qpnp_pon" => Some(Input::Power),
        "nav_key" => Some(Input::Navigation),
        _ => None,
    }
}

/// For the measured portrait axes only. No stretching, rotation or clipping.
pub fn screen_point(role: Input, x: i32, y: i32) -> Option<(u16, u16)> {
    if role == Input::Screen && (0..WIDTH as i32).contains(&x) && (0..HEIGHT as i32).contains(&y) {
        Some((x as u16, y as u16))
    } else {
        None
    }
}

/// Linux KGSL and upstream MSM reference values. Neither is a live GPU query.
pub const A512_ID: u32 = 0x0501_0200;
pub const A512_GMEM_BYTES: u32 = (256 + 16) * 1024;
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum GpuComparison {
    NoObservation,
    DifferentRevision,
    GmemMismatch,
    MatchesReference,
}
/// Numerical agreement is independent of submission, rendering and Metal.
pub const fn compare_gpu(observation: Option<(u32, u32)>) -> GpuComparison {
    match observation {
        None => GpuComparison::NoObservation,
        Some((id, _)) if id != A512_ID => GpuComparison::DifferentRevision,
        Some((_, bytes)) if bytes != A512_GMEM_BYTES => GpuComparison::GmemMismatch,
        Some(_) => GpuComparison::MatchesReference,
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    fn span(a: u64, b: u64) -> Span {
        Span::bounds(a, b).unwrap()
    }
    const BANK: Span = Span {
        start: 0x9500_0000,
        end: 0x1_fd7c_0000,
    };
    const RESERVED: Span = Span {
        start: 0xeb40_0000,
        end: 0xffda_0000,
    };
    const SPLASH: Span = Span {
        start: 0x9d40_0000,
        end: 0x9f70_0000,
    };
    #[test]
    fn half_open() {
        assert!(!span(1, 3).overlaps(span(3, 5)));
        assert!(span(1, 4).overlaps(span(3, 5)));
        assert_eq!(Span::sized(u64::MAX - 2, 3), None);
        assert_eq!(Span::bounds(1, 1), None);
        assert_eq!(Span::bounds(3, 1), None);
    }
    #[test]
    fn candidate_is_geometry_only() {
        assert_eq!(LAB_WINDOW.bytes(), 1 << 30);
        assert_eq!(check_window(LAB_WINDOW, &[BANK], &[RESERVED], &[]), Ok(()));
        assert_eq!(
            check_window(LAB_WINDOW, &[BANK], &[], &[]),
            Err(MapError::MissingMap)
        );
        assert_eq!(
            check_window(LAB_WINDOW, &[], &[RESERVED], &[]),
            Err(MapError::MissingMap)
        );
    }
    #[test]
    fn refuse_osborn_range() {
        let other = span(0xb000_0000, 0x1_0000_0000);
        assert_eq!(
            check_window(other, &[BANK], &[RESERVED], &[]),
            Err(MapError::Reserved(RESERVED))
        );
    }
    #[test]
    fn one_byte_overlap_is_enough() {
        let late = span(LAB_WINDOW.end() - 1, LAB_WINDOW.end() + 4);
        assert_eq!(
            check_window(LAB_WINDOW, &[BANK], &[RESERVED], &[late]),
            Err(MapError::LiveInput(late))
        );
        let outside = span(LAB_WINDOW.end(), LAB_WINDOW.end() + 1);
        assert!(check_window(LAB_WINDOW, &[BANK], &[RESERVED], &[outside]).is_ok());
    }
    #[test]
    fn reject_gaps_and_unaligned_windows() {
        let gap = [span(BANK.start, 0xb000_0000), span(0xb001_0000, BANK.end)];
        assert_eq!(
            check_window(LAB_WINDOW, &gap, &[RESERVED], &[]),
            Err(MapError::OutsideBank)
        );
        assert_eq!(
            check_window(
                span(LAB_WINDOW.start + 1, LAB_WINDOW.end),
                &[BANK],
                &[RESERVED],
                &[]
            ),
            Err(MapError::Unaligned)
        );
    }
    #[test]
    fn gold_and_silver() {
        for i in 0..4 {
            assert!(gold_16k(0x100 + i, 0x101122));
            assert!(!gold_16k(i, 0x1122));
            assert!(!gold_16k(0x100 + i, 0x1122));
        }
        assert!(!gold_16k(0x104, 0x101122));
        assert!(!gold_16k(0x100, 0xf01122));
    }
    #[test]
    fn padded_and_tight_are_different() {
        let get = |stride| {
            surface(SPLASH.start, WIDTH, HEIGHT, stride, SPLASH, LAB_WINDOW)
                .unwrap()
                .bytes()
        };
        assert_eq!(get(4320), 6_998_400);
        assert_eq!(get(4352), 7_050_240);
        assert_eq!(get(4352) - get(4320), 51_840);
    }
    #[test]
    fn reject_invalid_splash() {
        assert_eq!(
            surface(SPLASH.start, 1080, 2160, 4320, SPLASH, LAB_WINDOW),
            Err(FrameError::Geometry)
        );
        assert_eq!(
            surface(SPLASH.start, 1080, 1620, 4316, SPLASH, LAB_WINDOW),
            Err(FrameError::Pitch)
        );
        assert_eq!(
            surface(SPLASH.end - 4, 1080, 1620, 4320, SPLASH, LAB_WINDOW),
            Err(FrameError::Bounds)
        );
        assert_eq!(
            surface(u64::MAX - 3, 1080, 1620, 4320, SPLASH, LAB_WINDOW),
            Err(FrameError::Bounds)
        );
        assert_eq!(
            surface(SPLASH.start, 1080, 1620, 4320, SPLASH, SPLASH),
            Err(FrameError::OverlapsGuest)
        );
    }
    #[test]
    fn separate_input_buses() {
        for (bus, addr, name) in [
            (0x0c17_8000, 0x70, "synaptics_dsx_2"),
            (0x0c17_5000, 0x20, "touch_keypad"),
            (0x0c17_5000, 0x40, "stmpe_keypad"),
        ] {
            assert!(i2c_role(bus, addr).is_some());
            assert_eq!(i2c_role(bus, addr), input_role(name));
        }
        assert_eq!(i2c_role(0x0c17_8000, 0x4b), None);
        assert_eq!(i2c_role(0x0c17_5000, 0x70), None);
        assert_eq!(input_role("event3"), None);
    }
    #[test]
    fn no_keyboard_to_screen_leakage() {
        for (x, y) in [(0, 0), (1079, 1619)] {
            assert_eq!(
                screen_point(Input::Screen, x, y),
                Some((x as u16, y as u16))
            );
            assert_eq!(screen_point(Input::CapacitiveKeys, x, y), None);
        }
        for (x, y) in [(-1, 0), (1080, 0), (0, 1620), (0, -1)] {
            assert_eq!(screen_point(Input::Screen, x, y), None);
        }
    }
    #[test]
    fn chip_id_does_not_verify_gmem() {
        assert_eq!(compare_gpu(None), GpuComparison::NoObservation);
        assert_eq!(
            compare_gpu(Some((A512_ID, 0x80000))),
            GpuComparison::GmemMismatch
        );
        assert_eq!(
            compare_gpu(Some((A512_ID + 1, 0x44000))),
            GpuComparison::DifferentRevision
        );
        assert_eq!(
            compare_gpu(Some((A512_ID, 0x44000))),
            GpuComparison::MatchesReference
        );
    }
}
