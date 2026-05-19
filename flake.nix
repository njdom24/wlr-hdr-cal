{
  description = "HDR10 PQ curve shaper for Wayland compositors.";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
  };

  outputs = { self, nixpkgs }:
    let
      supportedSystems = [ "x86_64-linux" "aarch64-linux" "riscv64-linux" "i686-linux" ];
      forAllSystems = nixpkgs.lib.genAttrs supportedSystems;
    in
    {
      packages = forAllSystems (system:
        let
          pkgs = nixpkgs.legacyPackages.${system};
        in
        {
          wlr-hdr-cal = pkgs.stdenv.mkDerivation {
            pname = "wlr-hdr-cal";
            version = "git";
            src = ./.;

            nativeBuildInputs = with pkgs; [
              meson
              ninja
              pkg-config
              wayland-scanner
            ];

            buildInputs = with pkgs; [
              wayland
              wayland-protocols
              wlr-protocols
              tomlc17
              dbus
            ];

            installPhase = ''
              runHook preInstall
              mkdir -p $out/bin
              cp main $out/bin/wlr-hdr-cal
              runHook postInstall
            '';
          };
          default = self.packages.${system}.wlr-hdr-cal;
        }
      );

      apps = forAllSystems (system: {
        wlr-hdr-cal = {
          type = "app";
          program = "${self.packages.${system}.wlr-hdr-cal}/bin/wlr-hdr-cal";
        };
        default = self.apps.${system}.wlr-hdr-cal;
      });

      devShells = forAllSystems (system:
        let
          pkgs = nixpkgs.legacyPackages.${system};
        in
        {
          default = pkgs.mkShell {
            inputsFrom = [ self.packages.${system}.wlr-hdr-cal ];
          };
        }
      );
    };
}
