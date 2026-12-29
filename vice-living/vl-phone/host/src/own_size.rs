//! Every page picture gets a size of its own (issue #33).
//!
//! Runners that draw the game with their own PC engine (Tequila and Darner native) know a texture by its place in memory
//! and its description. The next page lands where a freed one was, and with the same size they went on showing the old
//! page: the phone jumped back and forth between two pages with every key. They forget a texture some 600 frames after
//! its last use, so a size may come back after a few thousand pages, not after a few.
//!
//! The JPEG isn't made anew. It is stored in whole blocks of 16 x 16, so 704 x 1216 pixels are in it anyway: a size in
//! the header is enough for these. More height comes from gray blocks below the page, in a section of their own (a
//! restart interval), a few bytes each. The script draws the page's part only.

use crate::{H, W};

const BLOCK: usize = 16;
const WIDTHS: u64 = 15; // 690..=704
const HEIGHTS: u64 = 139; // 1206..=1344

/// A Huffman table's code for one symbol: (bits, how many).
fn code(table: &[u8], symbol: u8) -> Option<(u32, u32)> {
    let (mut code, mut at) = (0u32, 16usize);
    for len in 1..=16u32 {
        for _ in 0..*table.get(len as usize - 1)? {
            if *table.get(at)? == symbol {
                return Some((code, len));
            }
            code += 1;
            at += 1;
        }
        code <<= 1;
    }
    None
}

/// The picture with the size that belongs to `n`, and that size. None when it isn't the kind of JPEG we expect (a plain
/// one of W x H in blocks of 16 x 16, without sections): it goes out as it is then.
pub fn give(jpeg: &[u8], n: u64) -> Option<(Vec<u8>, i32, i32)> {
    let (w, h) = (W + (n % WIDTHS) as i32, H + (n / WIDTHS % HEIGHTS) as i32);
    let word = |i: usize| Some(usize::from(*jpeg.get(i)?) << 8 | usize::from(*jpeg.get(i + 1)?));
    let mut tables: [Option<&[u8]>; 32] = [None; 32]; // by the class and number byte of the file
    let (mut i, mut size_at) = (2, None);
    let scan = loop {
        if *jpeg.get(i)? != 0xFF {
            return None;
        }
        let (kind, len) = (*jpeg.get(i + 1)?, word(i + 2)?);
        let part = jpeg.get(i + 4..i + 2 + len)?;
        match kind {
            0xC0 => {
                if word(i + 5)? != H as usize || word(i + 7)? != W as usize || part.len() != 15 || part[7] != 0x22 || part[10] != 0x11 || part[13] != 0x11 {
                    return None;
                }
                size_at = Some(i + 5);
            }
            0xC1..=0xC3 | 0xC5..=0xC7 | 0xC9..=0xCF | 0xDD => return None, // another way of coding, or sections of its own
            0xC4 => {
                let mut rest = part;
                while rest.len() > 17 {
                    let used = 17 + rest[1..17].iter().map(|&k| usize::from(k)).sum::<usize>();
                    *tables.get_mut(usize::from(rest[0]))? = Some(rest.get(1..used)?);
                    rest = &rest[used..];
                }
            }
            0xDA => {
                if part.first() != Some(&3) {
                    return None;
                }
                break part;
            }
            _ => {}
        }
        i += 2 + len;
    };
    let size_at = size_at?;
    if !jpeg.ends_with(&[0xFF, 0xD9]) {
        return None;
    }
    let mut out = Vec::with_capacity(jpeg.len() + 4096);
    out.extend_from_slice(&jpeg[..i]);
    out[size_at..size_at + 2].copy_from_slice(&(h as u16).to_be_bytes());
    out[size_at + 2..size_at + 4].copy_from_slice(&(w as u16).to_be_bytes());
    let blocks = |pixels: i32| (pixels as usize).div_ceil(BLOCK);
    let (across, rows, more) = (blocks(W), blocks(H), blocks(h).saturating_sub(blocks(H)));
    if more == 0 {
        out.extend_from_slice(&jpeg[i..]);
        return Some((out, w, h));
    }
    // A section is as long as the whole page: the page is the first one, the gray blocks are the second.
    let section = u16::try_from(across * rows).ok()?.to_be_bytes();
    out.extend_from_slice(&[0xFF, 0xDD, 0, 4, section[0], section[1]]);
    out.extend_from_slice(&jpeg[i..jpeg.len() - 2]);
    out.extend_from_slice(&[0xFF, 0xD0]);
    // One block of 16 x 16 is four of brightness and one of each color, each "no change" and "nothing more".
    let mut one = Vec::new();
    for (component, times) in [(0, 4), (1, 1), (2, 1)] {
        let ids = *scan.get(2 + 2 * component)?;
        let dc = code((*tables.get(usize::from(ids >> 4))?)?, 0)?;
        let ac = code((*tables.get(usize::from(0x10 | (ids & 15)))?)?, 0)?;
        for _ in 0..times {
            one.push(dc);
            one.push(ac);
        }
    }
    let (mut hold, mut bits) = (0u64, 0u32);
    let put = |out: &mut Vec<u8>, byte: u8| {
        out.push(byte);
        if byte == 0xFF {
            out.push(0);
        }
    };
    for _ in 0..across * more {
        for &(code, len) in &one {
            hold = hold << len | u64::from(code);
            bits += len;
            while bits >= 8 {
                bits -= 8;
                put(&mut out, (hold >> bits) as u8);
            }
            hold &= (1 << bits) - 1;
        }
    }
    if bits > 0 {
        put(&mut out, ((hold << (8 - bits)) as u8) | ((1u32 << (8 - bits)) - 1) as u8);
    }
    out.extend_from_slice(&[0xFF, 0xD9]);
    Some((out, w, h))
}
