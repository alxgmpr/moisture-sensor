# Radio-module decision record

Decision: retain **Ezurio BL54L15 453-00001R** in this candidate. It remains hand fitted; the existing assembly DNP flag must not be mistaken for an intentionally missing radio. Lower-cost candidates are not approved substitutions.

| Exact candidate | Evidence | Decision / remaining work |
|---|---|---|
| Ezurio BL54L10 **453-00225R** | The [combined BL54L10/15 datasheet](https://www.ezurio.com/documentation/datasheet-bl54l10-and-bl54l15-series) explicitly covers both modules and the shared host land pattern/antenna constraints. [Manufacturer part page](https://www.ezurio.com/part/453-00225r-1) and [DigiKey listing](https://www.digikey.com/en/products/detail/ezurio/453-00225R/26489510) identify this exact ordering code. | First cost-reduction candidate. Same host geometry is module-datasheet evidence, not inference from the SoC. Check pin functions and module assembly height against the selected revision before substitution. |
| Raytac **AN54LQ-10** | [Manufacturer product page](https://www.raytac.com/product/ins.php?index_id=165) identifies the L10 chip-antenna module. AN54LQ-P10 and AN54LQ-U10 are different antenna variants. | Not drop-in approved. Its module pads, outline, antenna orientation and host keepout need an overlay against the Ezurio footprint. Exact delivered price and assembly sourcing were not verified. Old MDBT naming is not sufficient for ordering. |
| Fanstel **BM15M**, **BM05M** | [Manufacturer module page](https://www.fanstel.com/bm15-nrf54l15-modules) lists separate module variants and prices. | BM05M is an L05 option, not an L10 substitute. Neither module footprint is assumed compatible. Require exact mechanical/pin drawings and a separate footprint/layout if selected. |

Retrieved supplier pages showed 453-00225R at $4.90 single quantity / $4.00 at 1000, with nonzero distributor stock. The manufacturer and distributor inventory counts differed, and a quoted lead time also appeared. These are page snapshots, not reserved stock or a purchase quote. Fanstel's page listed BM15M at $3.50 single / $3.21 at 1000 and BM05M at $3.00 / $2.86 at 1000. Currency, packaging, distributor fees, shipping, tax, hand assembly, inspection, rework and certification work must all enter **total cost**. No exact landed-cost winner has been established, so price alone has not changed U1.

## Firmware capacity is a build gate

Current `firmware/sensor/pm_static.yml` fixes a 0xD800 MCUboot region, 0x800 gap, two 0xAB000 slots and storage ending at **0x165000**. This layout cannot fit either the L10's 1012KiB NVM or the L05's 500KiB NVM unchanged. Do not modify the deployed L15 partition layout for an experimental part swap.

An existing September 21 build artifact has a 167,196-byte signed image; its map reports `_flash_used = 0x283CC` and `_image_ram_size = 0xC5C4` (50,628 bytes). A September 22 “latest” ELF also exists. These are **older artifacts**, not current-source L10/L05 build proofs, and static RAM size excludes a demonstrated runtime high-water margin. They suggest investigation is worthwhile; they do not approve L05.

For L10 first, create an isolated target build using the current application, current MCUboot/signing configuration, four-channel/lux additions and a target-specific partition map. Account for image header, signatures/TLVs, alignment and swap trailer in both slots, settings growth and rollback. Then measure worst-case RAM during BLE SMP upload, sensor retries and application work. L05 additionally requires a firm 96KiB RAM budget and future signed-image growth margin. Neither target was built or flashed during this hardware edit.

Only change the BOM after exact SKU availability, full cost, pin overlay, land pattern, antenna keepout, build fit and OTA recovery all pass. RF qualification remains required in the final enclosure above wet soil even for the footprint-compatible Ezurio variant.
