//! Optional portable telemetry probe. Never linked into the released application.
#![no_std]
#[panic_handler]
fn on_panic(_: &core::panic::PanicInfo) -> ! {
    extern "C" { fn abort() -> !; }
    unsafe { abort() }
}

/// # Safety
/// Caller owns count triples and count distinct writable output slots for this call.
/// Input and output must not alias. Only the C++ fixture calls this boundary.
#[no_mangle]
pub unsafe extern "C" fn rank_samples(input:*const u32,output:*mut u64,count:u32) -> u64 {
    let source=core::slice::from_raw_parts(input,3*count as usize);
    let ranks=core::slice::from_raw_parts_mut(output,count as usize);
    let mut total=0u64;
    for (row,to) in source.chunks_exact(3).zip(ranks.iter_mut()){
        total+=row[1] as u64;
        *to=((row[0] as u64)<<48)|((row[1] as u64)<<32)|row[2] as u64;
    }
    ranks.sort_unstable();
    total
}
