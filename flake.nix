{
  description = "dsp build flake";
  inputs = {
    nixpkgs.url = "github:nixos/nixpkgs/nixos-25.11";
  };

  outputs =
    { self, nixpkgs }:
    let
      system = "x86_64-linux";
      pkgs = import nixpkgs { inherit system; };
    in
    {
      formatter.${system} = pkgs.nixfmt-tree;
      devShells.${system}.default = pkgs.mkShell {
        buildInputs = [
          pkgs.gnumake
          pkgs.gdb
          pkgs.gf
          pkgs.libx11
          pkgs.raylib
        ];
      };
      packages.${system}.default = pkgs.stdenv.mkDerivation {
        name = "dsp";
        version = "0";

        src = ./.;

        enableParallelBuilding = true;

        patchPhase = ''
           substituteInPlace Makefile "LDFLAGS = -lm -Lraylib/lib -l:libraylib.a -lX11" "LDFLAGS = -lm -lraylib -lX11"
        '';

        installPhase = ''
          mkdir -p $out/bin
          cp dsp $out/bin/
        '';
      };
    };
}
