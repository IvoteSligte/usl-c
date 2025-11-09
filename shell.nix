{
  pkgs ? import <nixpkgs> { },
}:

pkgs.mkShell {
  stdenv = pkgs.overrideCC pkgs.stdenv pkgs.gcc14;
  packages = with pkgs; [
    gcc14
    cmake
    flex
    bison
  ];
}
