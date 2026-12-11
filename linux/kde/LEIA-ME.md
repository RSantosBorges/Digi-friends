# Digibobos para Linux

Lopmon, Veemon e Growlmon passeiam pela área de trabalho. Esta edição contém a
versão atual dos sprites, incluindo os novos quadros transparentes de Veemon e
Growlmon. É um applet do **KDE Plasma 6** com um programa de bandeja em Qt 6.
Funciona offline depois de instalado. Não exige o tema Prism Station.

## Instalar

Use uma sessão do KDE Plasma 6. O pacote não é um applet para GNOME, Cinnamon
ou Hyprland. Se faltarem dependências, instale as da sua distribuição:

| Distribuição | Comando |
| --- | --- |
| Fedora KDE | `sudo dnf install gcc-c++ pkgconf-pkg-config qt6-qtbase-devel` |
| CachyOS KDE / Arch KDE | `sudo pacman -S --needed gcc pkgconf qt6-base` |

Extraia o arquivo, abra um terminal na pasta `Digibobos-Linux` e execute:

```bash
bash instalar.sh --check
bash instalar.sh --instalar
```

O instalador compila o programa contra o Qt da própria máquina e instala
somente no usuário atual, sem sudo. Abra **Digibobos** pelo menu do KDE
ou execute `~/.local/bin/digibobos`. Para abrir a bandeja automaticamente ao
entrar no KDE, use `bash instalar.sh --instalar --autostart` em vez do comando
de instalação padrão.

Se a cópia dos arquivos nesta versão for interrompida, repita o mesmo comando
de instalação. Se o instalador apontar um destino existente sem marcador,
confira sua origem antes de mover o item para um backup e repetir o comando.
Preserve os arquivos cuja origem você não conseguiu confirmar. O instalador
usa identificadores de menu e autostart próprios do KDE nas instalações
novas, compatíveis com a presença do atalho antigo do COSMIC.

## Usar e remover

- Clique ou arraste os pets. Na bandeja, clique com o botão direito para
  pausar, guardar os pets ou chamar qualquer dupla e o trio. Os personagens pausam se
  a janela ativa estiver em tela cheia.
- **Sair**, no menu da bandeja, fecha a edição Digibobos e remove os pets da
  área de trabalho; é possível reabrir pelo menu do KDE.
- A versão Linux mantém um único ícone de bandeja por sessão. O applet é
  colocado na atividade atual ao iniciar, se ainda não houver um nela.
- Digibobos não substitui o antigo **Digimon de Mesa**. Se já o usa, feche
  ou guarde o antigo pela bandeja antes de abrir Digibobos para não ver duas
  turmas. Os arquivos da edição antiga não são alterados.
- Para desinstalar, selecione **Sair** no Digibobos. Dentro do Plasma,
  execute `bash instalar.sh --desinstalar` na pasta extraída.

O código do applet, os sprites e o código da bandeja vêm no pacote.
Os diálogos e interações surpresa estão no código: evite ler `Dueto.js` se
quiser descobri-los durante o uso. Projeto de fã não oficial; sprites de
Veemon e Growlmon derivados das folhas de Eston12 editadas pelo Renato.

### Referências de dependências

- [Qt 6 no Fedora](https://packages.fedoraproject.org/pkgs/qt6-qtbase/qt6-qtbase-devel/)
- [Qt 6 no Arch](https://archlinux.org/packages/extra/x86_64/qt6-base/)
- [Scripts do desktop Plasma](https://develop.kde.org/docs/plasma/scripting/)
