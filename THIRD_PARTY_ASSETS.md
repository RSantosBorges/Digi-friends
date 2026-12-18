# Third-party artwork

The MIT license applies to the project’s own code and documentation. It does not grant rights to Digimon characters, the supplied sprite sheets or the legacy application icons. The legacy credits identify Veemon and Growlmon sprites as derived from sheets by Eston12 and edited by Renato. No redistributable license for those files was established.

The source tree uses a separate local folder set by CMake’s **DIGI_ASSET_ROOT**. The local builds preserve the 1.4.0 images byte for byte. The Windows executable and the unified Linux executable embed the graphics. The legacy Linux bundles carry them alongside their launchers. These local builds also contain the art and require clearance before redistribution.

| Edition | Required paths relative to the asset root |
| --- | --- |
| Windows | **windows/digifriends.ico** and **windows/sprites/** |
| COSMIC | **cosmic/digifriends.png** and **cosmic/sprites/** |
| KDE | **kde/bandeja/icone.png** and the sprites in **kde/widget/contents/ui/** |

The sprite trees use **small-0.png** through **small-14.png**, **portrait-0.png** through **portrait-4.png**, and **veemon/** and **growlmon/** subdirectories. Each subdirectory contains front and back frames 0 to 5, crouch, hop, sit, damage and portraits. The original explanatory diagrams under **docs/** contain no third-party artwork.

Older artwork trees are accepted without modification: the packagers map the legacy icon filenames to the canonical names above.
