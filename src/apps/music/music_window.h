#pragma once

// OKARU: interfaz de Valandy. Barra lateral (Inicio, la biblioteca y las listas), cabecera con atrás/adelante y
// búsqueda, contenido con listas virtuales (miles de canciones sin trabarse), un panel acoplado con la cola o la letra
// si la ventana es ancha, y abajo la canción que suena.
// Al tocar la canción de abajo se abre el reproductor a pantalla completa (como YouTube Music): carátula grande y un
// panel con la cola («A continuación») y la letra. Los cambios del reproductor actualizan la barra de abajo y la fila
// actual sin reconstruir la escena.

#include "apps/music/audio_player.h"
#include "apps/music/library.h"
#include "apps/music/lyrics.h"
#include "apps/music/mpris_server.h"
#include "apps/music/music_state.h"
#include "apps/music/online.h"
#include "apps/music/playlists.h"
#include "apps/music/servers.h"
#include "apps/music/youtube.h"
#include "ui/controls/scroll_view.h"

#include <chrono>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

class AnimationManager;
class Button;
class Image;
class Flex;
class ScrollView;
class Input;
class Label;
class Node;
class Slider;
class VirtualListView;
struct KeyboardEvent;

namespace okaru::apps {
  class OkaruApp;
  class PortalFileChooser;
} // namespace okaru::apps

namespace okaru::music {

  class CoverImage;
  class LyricsBlock;
  class WaveSeekBar;
  class TrackListAdapter;
  class AlbumGridAdapter;
  class NameListAdapter;

  enum class View : std::uint8_t { Albums, Artists, Songs, Genres, Settings, Playlist, ForYou };
  // Pestañas del reproductor a pantalla completa.
  enum class PlayerTab : std::uint8_t { Queue, Lyrics };

  class MusicWindow {
  public:
    explicit MusicWindow(apps::OkaruApp& app);
    ~MusicWindow();

  private:
    // Qué se está mirando dentro de una vista: la lista, o un álbum/artista/género abierto.
    struct Detail {
      enum class Kind : std::uint8_t { None, Album, Artist, Genre } kind = Kind::None;
      std::size_t index = 0;
      bool operator==(const Detail&) const = default;
    };
    // Un lugar de la biblioteca: lo que guardan «Atrás» y «Adelante».
    struct Place {
      View view = View::ForYou;
      Detail detail = {};
      std::int64_t playlist = 0;
      bool operator==(const Place&) const = default;
    };

    [[nodiscard]] std::unique_ptr<Node> build(float width, float height, float scale);
    [[nodiscard]] std::unique_ptr<Node> buildHeader(float width, float scale);
    [[nodiscard]] std::unique_ptr<Node> buildSidebar(float height, float scale);
    [[nodiscard]] std::unique_ptr<Node> buildContent(float width, float height, float scale);
    [[nodiscard]] std::unique_ptr<Node> buildNowPlaying(float width, float scale);
    // Miniventana: con la ventana pequeña (flotante), solo carátula, canción y controles.
    [[nodiscard]] std::unique_ptr<Node> buildMini(float width, float height, float scale);
    // Pantalla completa (estilo Spotify): fondo con la carátula, la canción grande abajo y los controles.
    [[nodiscard]] std::unique_ptr<Node> buildFullscreen(float width, float height, float scale);
    void setFullscreen(bool fullscreen);
    // Fondo de lava de la pantalla completa: manchas suaves con los colores de la carátula, moviéndose despacio.
    void applyLavaColors(const std::string& cover);
    void stepFrame(); // lava y barra ondulada, en cada cuadro
    [[nodiscard]] std::unique_ptr<Node> buildFullPlayer(float width, float height, float scale);
    // Pestañas con la cola y la letra: acopladas a la derecha de la biblioteca o dentro del reproductor completo.
    void buildPanel(Flex& panel, float width, float scale);
    void togglePanel(PlayerTab tab);
    [[nodiscard]] std::unique_ptr<Node> buildQueuePanel(float width, float scale);
    [[nodiscard]] std::unique_ptr<Node> buildLyricsPanel(float width, float scale);
    [[nodiscard]] std::unique_ptr<Node> buildSettings(float width, float height, float scale);
    // Fuentes de letra o carátula en orden, con interruptor y flechas para subir/bajar.
    [[nodiscard]] std::unique_ptr<Node> buildSourceList(SourceOrder& sources, bool lyrics, float width, float scale);

    // Ajustes: los aplica al reproductor y los guarda.
    void applySettings();
    // Letra de la canción actual según el orden de fuentes; si toca internet, la pide y vuelve a resolver al llegar.
    void resolveLyrics();
    void cancelLyricAnimations();
    void updateLyricsHighlight();
    void centerLyricLine();
    [[nodiscard]] double estimatedPosition() const;
    // Carátulas que faltan, de internet (si está activo), una a una.
    void fetchMissingCovers();
    void applyCover(const std::vector<std::string>& paths, const std::string& cover);
    // Servidores: sincronizar su catálogo, quitar uno, y el formulario para agregar.
    void syncServers();
    void syncServer(const std::string& id);
    void removeServer(const std::string& id);
    void submitServer();
    [[nodiscard]] std::unique_ptr<Node> buildServerForm(Flex& card, float width, float scale);
    // YouTube Music: inicio de sesión con un perfil aislado del navegador elegido.
    [[nodiscard]] std::unique_ptr<Node> buildYouTubeForm(Flex& card, float width, float scale);
    void startYouTubeLogin();
    // Origen que se explora (ver MusicState::source).
    void setSource(std::string source);
    [[nodiscard]] bool inSource(const std::string& path) const;
    // Origen de una canción ("local" o id del servidor; vacío si su servidor ya no está) y su nombre visible.
    [[nodiscard]] std::string originOf(const std::string& path) const;
    [[nodiscard]] std::string originName(const std::string& origin) const;
    // Con un origen elegido solo se ven sus listas; con «Todos», todas.
    [[nodiscard]] bool showsPlaylist(const Playlist& list) const;
    // Lista a la que se pueden agregar estas canciones desde el menú.
    [[nodiscard]] bool acceptsSongs(const Playlist& list, const std::vector<std::string>& paths) const;
    [[nodiscard]] const Server* sourceServer() const;
    // Búsqueda en el catálogo de YouTube Music (con el origen en YouTube Music).
    void searchYouTube();
    [[nodiscard]] std::unique_ptr<Node> buildItemTracks(
        std::vector<std::string> items, float scale, std::int64_t playlist = 0, std::vector<std::size_t> positions = {}
    );
    // Carátula de una canción que suena y no está en la biblioteca (resultado de YouTube Music).
    void fetchExtraCover(const std::string& item);
    // Recomendaciones («Para ti»): portada de YouTube Music y estantes de la biblioteca.
    [[nodiscard]] std::unique_ptr<Node> buildForYou(float width, float height, float scale);
    void loadHome(bool force);
    void playCard(const YtCard& card, const std::string& key);
    // Radio de una canción (de YouTube Music, o buscada ahí por título y artista).
    void startRadio(const std::string& path);
    // Reproduce canciones que pueden no estar en la biblioteca (las recuerda para mostrarlas).
    void playExtra(std::vector<Track> tracks, std::size_t start);
    [[nodiscard]] const Server* youTubeServer() const;
    // Carátula de una tarjeta: la ruta en la caché, o vacía mientras se descarga.
    [[nodiscard]] std::string cardCover(const std::string& url);
    // Resuelve por adelantado las próximas canciones de YouTube Music de la cola.
    void prefetchUpcoming();
    [[nodiscard]] std::unique_ptr<Node> buildEmpty(float width, float height, float scale);
    [[nodiscard]] std::unique_ptr<Node> buildTracks(std::vector<std::size_t> tracks, bool numbers, float scale);
    [[nodiscard]] std::unique_ptr<Node> buildAlbums(std::vector<std::size_t> albums, float width, float scale);
    [[nodiscard]] std::unique_ptr<Node> buildDetailHeader(
        const char* glyph, const char* kind, const std::string& cover, std::string title, std::string subtitle,
        std::vector<std::string> items, float width, float scale, std::unique_ptr<Node> extra = nullptr
    );
    // Selector de orden y botón para invertirlo de la vista actual (Álbumes, Artistas, Canciones, Géneros).
    [[nodiscard]] std::unique_ptr<Node> buildSortControls(float scale);
    // Índices de la vista actual en el orden elegido (en caché hasta que cambie la biblioteca).
    [[nodiscard]] const std::vector<std::size_t>& sorted();
    [[nodiscard]] bool onKey(const KeyboardEvent& event);

    // Menú de una o varias canciones (clic derecho): siguiente, cola, me gusta, listas. Con `playlist`, también
    // «quitar de esta lista» (la canción en `index`).
    struct MenuEntry {
      std::string label;
      std::function<void()> action;
      bool separator = false;
    };
    // `playlist`/`index`: la fila es de esa lista; `queueIndex`: la fila es de la cola (se puede quitar de ella).
    void openSongMenu(
        std::vector<std::string> paths, float x, float y, std::int64_t playlist = 0, std::size_t index = 0,
        std::int64_t queueIndex = -1
    );
    [[nodiscard]] std::unique_ptr<Node> buildMenu(float width, float height, float scale);
    // Diálogo con un nombre (nueva lista o renombrar).
    enum class Dialog : std::uint8_t { None, NewPlaylist, RenamePlaylist, AddServer, YouTubeLogin };
    void openDialog(Dialog dialog, std::vector<std::string> paths = {});
    void submitDialog();
    [[nodiscard]] std::unique_ptr<Node> buildDialog(float width, float height, float scale);
    [[nodiscard]] std::string playlistName(const Playlist& list) const;
    void openPlaylist(std::int64_t id);
    void toggleLike(const std::string& path);
    // Menú «agregar a una lista» de la canción que suena, sobre su botón.
    void openAddToPlaylist();

    void setModel(Model model);
    void rescan();
    void addFolder();
    void removeFolder(std::size_t index);
    void saveState();
    void show(View view);
    void setFullPlayer(bool open);
    // Entrada con rebote del reproductor completo, de la canción nueva y de la letra (tras construir la escena).
    void startAnimations();
    void hideLibraryUnderPlayer();
    // Lleva el reproductor completo a visible u oculto desde donde esté ahora (interrumpible).
    void settleFullPlayer(AnimationManager& anim, bool visible, std::function<void()> done);
    void open(Detail detail);
    void go(const Place& place);    // con historial
    void enter(const Place& place); // sin él
    bool step(std::vector<Place>& from, std::vector<Place>& to);
    void back();
    void forward();
    [[nodiscard]] std::vector<std::string> pathsOf(const std::vector<std::size_t>& tracks) const;
    void playItems(const std::vector<std::string>& items, std::size_t start, bool shuffle);
    void onPlayerChange(bool structural);
    void refreshNowPlaying();
    [[nodiscard]] const Track* trackForItem(const std::string& item) const;
    [[nodiscard]] const Track* currentTrack() const;
    [[nodiscard]] std::string albumArtistName(const Album& album) const;

    apps::OkaruApp& m_app;
    Library m_library;
    OnlineService m_online;
    Playlists m_playlists;
    std::int64_t m_playlistId = 0; // lista abierta (View::Playlist)
    std::vector<MenuEntry> m_menu;
    float m_menuX = 0.0F;
    float m_menuY = 0.0F;
    Dialog m_dialog = Dialog::None;
    std::string m_dialogText;
    std::vector<std::string> m_dialogPaths; // canciones para la lista nueva
    Input* m_dialogInput = nullptr;
    std::string m_titleFont; // familia de la fuente de firma del nombre (vacía si no cargó)
    Button* m_likeButton = nullptr;
    std::unique_ptr<RemoteSources> m_remote;
    enum class ServerStatus : std::uint8_t { Idle, Syncing, Ready, Failed };
    std::unordered_map<std::string, ServerStatus> m_serverStatus;
    std::unordered_map<std::string, std::size_t> m_serverCount;
    struct ServerForm {
      ServerKind kind = ServerKind::Jellyfin;
      std::string name;
      std::string url;
      std::string user;
      std::string password;
      std::string error;
      bool busy = false;
    };
    ServerForm m_serverForm;
    struct YouTubeForm {
      std::vector<Browser> browsers;
      std::size_t browser = 0;
      bool waiting = false;
      std::string error;
    };
    YouTubeForm m_ytForm;
    YouTubeLogin m_ytLogin;
    Timer m_ytSearchTimer;
    std::string m_ytQuery;                // búsqueda cuyos resultados se muestran
    std::vector<std::string> m_ytResults; // sus rutas ("yt://…")
    bool m_ytSearching = false;
    Button* m_addToButton = nullptr;
    bool m_menuAbove = false; // el menú se abre hacia arriba (desde la barra de abajo)
    Model m_model;
    MusicState m_state;
    AudioPlayer m_player;
    std::unique_ptr<apps::PortalFileChooser> m_chooser;
    std::unordered_map<std::string, std::size_t> m_byPath; // ruta → índice en m_model.tracks
    // Toda la biblioteca, aunque se explore un solo origen: la cola, la canción actual y las listas ven todo.
    std::vector<Track> m_all;
    std::unordered_map<std::string, std::size_t> m_allByPath;
    std::unordered_map<std::string, Track> m_extraTracks; // resultados de YouTube Music fuera de la biblioteca
    std::unordered_set<std::string> m_extraCovers;         // carátulas de esos resultados ya pedidas
    std::unique_ptr<StreamResolver> m_streams;
    std::vector<YtShelf> m_home;
    bool m_homeLoading = false;
    bool m_homeLoaded = false;
    std::unordered_set<std::string> m_homeExpanded;               // estantes con «ver todo»
    std::unordered_map<std::string, std::string> m_cardCovers;    // URL → carátula en la caché
    std::unordered_set<std::string> m_cardCoversPending;
    std::string m_cardLoading; // tarjeta que se está abriendo (muestra la ruedita)

    View m_view = View::ForYou;
    Detail m_detail;
    std::vector<Place> m_past;
    std::vector<Place> m_future;
    ScrollViewState m_sidebarScroll;
    bool m_dockFits = false; // la ventana tiene ancho para el panel acoplado
    bool m_dock = false;     // y está a la vista
    std::string m_query;
    bool m_focusSearch = false;
    bool m_fullPlayer = false;
    PlayerTab m_playerTab = PlayerTab::Queue;
    std::string m_fullPlayerItem; // canción que muestra el reproductor completo (si cambia, se rehace)
    bool m_scrollQueueToCurrent = false;
    ScrollViewState m_queueScroll;
    // Animaciones: qué toca animar tras la próxima construcción y los nodos que se mueven.
    bool m_animateOpen = false;
    bool m_animateTrack = false;
    bool m_animateLyrics = false;
    bool m_closing = false;
    Node* m_fullRoot = nullptr;
    Node* m_libraryView = nullptr; // barra lateral y contenido: debajo del reproductor completo, oculta mientras está abierto
    Button* m_playerToggle = nullptr;
    Node* m_fullCover = nullptr;
    Node* m_fullInfo = nullptr;
    Node* m_fullPanel = nullptr;
    LyricsBlock* m_lyricsBlock = nullptr;
    bool m_centerLyric = false;
    float m_lyricT = 0.0F;     // avance de la transición entre líneas (con rebote pasa de 1)
    float m_scrollFrom = 0.0F; // desplazamiento al empezar la transición
    float m_lyricAnchor = -1.0F; // foco de atenuación de la letra (se desliza entre líneas)
    double m_stalePosition = -1.0; // posición de la canción anterior, hasta que llegue la de la nueva     // etiqueta que vuelve a su tamaño en la transición en curso
    Timer m_lyricsTick;
    Timer m_frameTick;
    std::vector<Image*> m_lavaBlobs;
    WaveSeekBar* m_wave = nullptr;
    std::chrono::steady_clock::time_point m_lavaLast = std::chrono::steady_clock::now();
    std::string m_lavaCover;
    float m_lavaWidth = 0.0F;
    float m_lavaHeight = 0.0F;
    std::chrono::steady_clock::time_point m_lavaStart = std::chrono::steady_clock::now();
    double m_lastPosition = -1.0;
    std::chrono::steady_clock::time_point m_positionAt;
    float m_fullY = 0.0F;
    float m_coverX = 0.0F;
    float m_infoX = 0.0F;
    float m_panelX = 0.0F;
    float m_animScale = 1.0F;
    float m_windowWidth = 0.0F;
    bool m_rail = false; // barra lateral solo con iconos
    float m_libraryScale = 1.0F;
    ScrollViewState m_lyricsScroll;
    Library::Progress m_progress;

    // Por vista (y detalle): la posición del scroll sobrevive a las reconstrucciones.
    std::unordered_map<std::uint64_t, ScrollViewState> m_scroll;
    std::unordered_map<std::uint32_t, std::vector<std::size_t>> m_sorted; // (vista, orden, invertido) → índices
    std::unique_ptr<TrackListAdapter> m_trackAdapter;
    std::unique_ptr<TrackListAdapter> m_queueAdapter; // la cola del reproductor completo
    std::unique_ptr<AlbumGridAdapter> m_albumAdapter;
    std::unique_ptr<NameListAdapter> m_nameAdapter;

    // Nodos de la escena que se actualizan sin reconstruir.
    VirtualListView* m_trackList = nullptr;
    VirtualListView* m_queueList = nullptr;
    Input* m_search = nullptr;
    CoverImage* m_nowCover = nullptr;
    CoverImage* m_miniBackground = nullptr;
    Label* m_nowTitle = nullptr;
    Label* m_nowArtist = nullptr;
    Button* m_playButton = nullptr;
    Button* m_shuffleButton = nullptr;
    Button* m_repeatButton = nullptr;
    Slider* m_timeline = nullptr;
    Label* m_positionLabel = nullptr;
    Label* m_durationLabel = nullptr;
    bool m_syncingTimeline = false; // Slider::setValue avisa como si lo moviera el usuario
    std::string m_shownItem;        // canción que muestra la barra de abajo

    // Letra de la canción actual.
    Lyrics m_lyrics;
    std::string m_lyricsItem;
    std::unordered_set<std::string> m_lyricsFetching;
    ScrollView* m_lyricsView = nullptr;
    std::vector<int> m_lyricLabelOf; // índice de etiqueta por línea de la letra (-1: estrofa vacía)
    long m_lyricIndex = -1;
    AnimationManager* m_lyricAnimations = nullptr; // de la app: sobrevive a las reconstrucciones
    // Carátulas en camino (para no pedir dos veces) y reconstrucción diferida al llegar varias.
    std::unordered_set<std::string> m_coversFetching;
    Timer m_coverRebuild;
    Label* m_crossfadeLabel = nullptr;
    std::array<Label*, kEqBands.size()> m_eqLabels{};

    std::unique_ptr<MprisServer> m_mpris; // último: se va antes que m_player
  };

} // namespace okaru::music
