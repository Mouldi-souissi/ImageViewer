
#include <wx/wx.h>
#include <wx/dcbuffer.h>
#include <wx/filename.h>
#include <wx/dir.h>
#include <wx/dnd.h>
#include <wx/filedlg.h>
#include <wx/icon.h>

#include <algorithm>
#include <vector>
#include <cmath>
#include <functional>
#include <new>

// ============================================================
// Image safety limits
// ============================================================

constexpr int MAX_IMAGE_DIMENSION = 30000;
constexpr double MAX_IMAGE_PIXELS = 150000000.0;

// ============================================================
// Menu IDs
// ============================================================

enum
{
    ID_Open = wxID_HIGHEST + 1,
    ID_OpenFolder,
    ID_SaveAs,
    ID_ZoomIn,
    ID_ZoomOut,
    ID_ActualSize,
    ID_FitToWindow,
    ID_Previous,
    ID_Next
};

class MainFrame;

// ============================================================
// Image Canvas
// ============================================================

class ImageCanvas : public wxPanel
{
public:
    ImageCanvas(wxWindow *parent)
        : wxPanel(parent)
    {
        SetBackgroundColour(wxColour(238, 243, 250));
        SetBackgroundStyle(wxBG_STYLE_PAINT);

        SetCursor(wxCursor(wxCURSOR_ARROW));

        Bind(wxEVT_PAINT, &ImageCanvas::OnPaint, this);

        Bind(wxEVT_SIZE, [this](wxSizeEvent &event)
             {
            InvalidateBitmapCache();
            Refresh();
            event.Skip(); });

        Bind(wxEVT_MOUSEWHEEL, &ImageCanvas::OnMouseWheel, this);
        Bind(wxEVT_LEFT_DCLICK, &ImageCanvas::OnDoubleClick, this);

        // Panning events.
        Bind(wxEVT_LEFT_DOWN, &ImageCanvas::OnLeftDown, this);
        Bind(wxEVT_LEFT_UP, &ImageCanvas::OnLeftUp, this);
        Bind(wxEVT_MOTION, &ImageCanvas::OnMouseMotion, this);

        Bind(
            wxEVT_MOUSE_CAPTURE_LOST,
            &ImageCanvas::OnCaptureLost,
            this);
    }

    void SetZoomChangedCallback(std::function<void()> callback)
    {
        zoomChangedCallback = callback;
    }

    bool IsZoomed() const
    {
        return std::abs(zoomFactor - 1.0) > 0.01;
    }

    void SetImage(const wxImage &image)
    {
        if (!image.IsOk())
            return;

        // Keep the original image untouched.
        originalImage = image;

        InvalidateBitmapCache();

        zoomFactor = 1.0;
        offsetX = 0;
        offsetY = 0;

        dragging = false;

        UpdateCursor();
        Refresh();
        NotifyZoomChanged();
    }

    bool HasImage() const
    {
        return originalImage.IsOk();
    }

    void ZoomIn()
    {
        wxSize size = GetClientSize();

        ApplyZoom(
            1.15,
            wxPoint(size.x / 2, size.y / 2));
    }

    void ZoomOut()
    {
        wxSize size = GetClientSize();

        ApplyZoom(
            1.0 / 1.15,
            wxPoint(size.x / 2, size.y / 2));
    }

    void ActualSize()
    {
        if (!HasImage())
            return;

        zoomFactor = 1.0;

        offsetX = 0;
        offsetY = 0;

        InvalidateBitmapCache();

        UpdateCursor();
        Refresh();
        NotifyZoomChanged();
    }

    void FitToWindow()
    {
        zoomFactor = 1.0;

        offsetX = 0;
        offsetY = 0;

        InvalidateBitmapCache();

        UpdateCursor();
        Refresh();
        NotifyZoomChanged();
    }

private:
    wxImage originalImage;

    // Cached scaled bitmap.
    wxBitmap cachedBitmap;
    wxSize cachedBitmapSize;
    bool bitmapCacheValid = false;

    double zoomFactor = 1.0;

    double offsetX = 0;
    double offsetY = 0;

    bool dragging = false;

    wxPoint dragStart;

    double dragStartOffsetX = 0;
    double dragStartOffsetY = 0;

    std::function<void()> zoomChangedCallback;

    static constexpr double MIN_ZOOM = 1.0;
    static constexpr double MAX_ZOOM = 3.0;
    static constexpr double ZOOM_STEP = 1.15;

    // --------------------------------------------------------
    // Bitmap cache
    // --------------------------------------------------------

    void InvalidateBitmapCache()
    {
        cachedBitmap = wxBitmap();
        cachedBitmapSize = wxSize(0, 0);
        bitmapCacheValid = false;
    }

    // --------------------------------------------------------
    // Zoom notification
    // --------------------------------------------------------

    void NotifyZoomChanged()
    {
        if (zoomChangedCallback)
            zoomChangedCallback();
    }

    // --------------------------------------------------------
    // Cursor
    // --------------------------------------------------------

    void UpdateCursor()
    {
        if (dragging || zoomFactor > 1.01)
            SetCursor(wxCursor(wxCURSOR_HAND));
        else
            SetCursor(wxCursor(wxCURSOR_ARROW));
    }

    // --------------------------------------------------------
    // Image scaling
    // --------------------------------------------------------

    double GetFitScale() const
    {
        if (!HasImage())
            return 1.0;

        wxSize canvasSize = GetClientSize();

        if (canvasSize.x <= 0 || canvasSize.y <= 0)
            return 1.0;

        double scaleX =
            static_cast<double>(canvasSize.x) /
            originalImage.GetWidth();

        double scaleY =
            static_cast<double>(canvasSize.y) /
            originalImage.GetHeight();

        return std::min(scaleX, scaleY);
    }

    wxRect GetImageRect() const
    {
        if (!HasImage())
            return wxRect();

        wxSize canvasSize = GetClientSize();

        double scale = GetFitScale() * zoomFactor;

        int width =
            static_cast<int>(originalImage.GetWidth() * scale);

        int height =
            static_cast<int>(originalImage.GetHeight() * scale);

        int x =
            (canvasSize.x - width) / 2 +
            static_cast<int>(offsetX);

        int y =
            (canvasSize.y - height) / 2 +
            static_cast<int>(offsetY);

        return wxRect(x, y, width, height);
    }

    // --------------------------------------------------------
    // Painting
    // --------------------------------------------------------

    void OnPaint(wxPaintEvent &)
    {
        wxAutoBufferedPaintDC dc(this);

        dc.SetBackground(wxBrush(wxColour(238, 243, 250)));
        dc.Clear();

        if (!HasImage())
            return;

        wxRect imageRect = GetImageRect();

        if (imageRect.width <= 0 || imageRect.height <= 0)
            return;

        wxSize requiredSize(
            imageRect.width,
            imageRect.height);

        // Rebuild the bitmap only when necessary.
        if (!bitmapCacheValid || cachedBitmapSize != requiredSize)
        {
            try
            {
                wxImage scaledImage = originalImage.Scale(
                    requiredSize.x,
                    requiredSize.y,
                    wxIMAGE_QUALITY_HIGH);

                if (!scaledImage.IsOk())
                    return;

                wxBitmap newBitmap(scaledImage);

                if (!newBitmap.IsOk())
                    return;

                // Replace the cache only after successful creation.
                cachedBitmap = newBitmap;
                cachedBitmapSize = requiredSize;
                bitmapCacheValid = true;
            }
            catch (const std::bad_alloc &)
            {
                wxLogError(
                    "Not enough memory to scale this image.");

                return;
            }
        }

        if (!cachedBitmap.IsOk())
            return;

        dc.DrawBitmap(
            cachedBitmap,
            imageRect.x,
            imageRect.y,
            true);
    }

    // --------------------------------------------------------
    // Zoom
    // --------------------------------------------------------

    void ApplyZoom(
        double factor,
        const wxPoint &mousePosition)
    {
        if (!HasImage())
            return;

        double newZoom = zoomFactor * factor;

        newZoom = std::max(
            MIN_ZOOM,
            std::min(MAX_ZOOM, newZoom));

        if (std::abs(newZoom - zoomFactor) < 0.0001)
            return;

        double actualFactor = newZoom / zoomFactor;

        wxSize canvasSize = GetClientSize();

        double centerX = canvasSize.x / 2.0;
        double centerY = canvasSize.y / 2.0;

        // Keep the image point under the mouse stationary.
        offsetX =
            mousePosition.x -
            centerX -
            (mousePosition.x - centerX - offsetX) *
                actualFactor;

        offsetY =
            mousePosition.y -
            centerY -
            (mousePosition.y - centerY - offsetY) *
                actualFactor;

        zoomFactor = newZoom;

        InvalidateBitmapCache();

        UpdateCursor();
        Refresh();
        NotifyZoomChanged();
    }

    void OnMouseWheel(wxMouseEvent &event)
    {
        if (!HasImage())
            return;

        int rotation = event.GetWheelRotation();

        if (rotation > 0)
        {
            ApplyZoom(
                ZOOM_STEP,
                event.GetPosition());
        }
        else if (rotation < 0)
        {
            ApplyZoom(
                1.0 / ZOOM_STEP,
                event.GetPosition());
        }
    }

    void OnDoubleClick(wxMouseEvent &event)
    {
        if (!HasImage())
            return;

        if (zoomFactor > 1.01)
        {
            FitToWindow();
        }
        else
        {
            ApplyZoom(
                2.0,
                event.GetPosition());
        }
    }

    // --------------------------------------------------------
    // Panning
    // --------------------------------------------------------

    void OnLeftDown(wxMouseEvent &event)
    {
        if (!HasImage())
            return;

        if (zoomFactor <= 1.01)
            return;

        dragging = true;

        dragStart = event.GetPosition();

        dragStartOffsetX = offsetX;
        dragStartOffsetY = offsetY;

        SetCursor(wxCursor(wxCURSOR_HAND));

        if (!HasCapture())
            CaptureMouse();

        Refresh();
        event.Skip();
    }

    void OnMouseMotion(wxMouseEvent &event)
    {
        if (!dragging)
            return;

        if (!event.LeftIsDown())
        {
            StopDragging();
            return;
        }

        wxPoint currentPosition = event.GetPosition();

        int deltaX =
            currentPosition.x - dragStart.x;

        int deltaY =
            currentPosition.y - dragStart.y;

        offsetX = dragStartOffsetX + deltaX;
        offsetY = dragStartOffsetY + deltaY;

        // Panning changes only position, not bitmap dimensions.
        // The cached bitmap can be reused.
        Refresh();
    }

    void OnLeftUp(wxMouseEvent &)
    {
        StopDragging();
    }

    void OnCaptureLost(wxMouseCaptureLostEvent &)
    {
        StopDragging();
    }

    void StopDragging()
    {
        if (!dragging)
            return;

        dragging = false;

        if (HasCapture())
            ReleaseMouse();

        UpdateCursor();
        Refresh();
    }
};

// ============================================================
// Drag and Drop
// ============================================================

class ImageDropTarget : public wxFileDropTarget
{
public:
    explicit ImageDropTarget(MainFrame *frame)
        : mainFrame(frame)
    {
    }

    bool OnDropFiles(
        wxCoord x,
        wxCoord y,
        const wxArrayString &filenames) override;

private:
    MainFrame *mainFrame;
};

// ============================================================
// Main Frame
// ============================================================

class MainFrame : public wxFrame
{
public:
    MainFrame()
        : wxFrame(
              nullptr,
              wxID_ANY,
              "Image Viewer",
              wxDefaultPosition,
              wxSize(1000, 700))
    {
        // Set application icon from embedded Windows resource.
#ifdef __WXMSW__
        wxIcon appIcon;

        appIcon.LoadFile(
            "IDI_APP",
            wxBITMAP_TYPE_ICO_RESOURCE);

        if (appIcon.IsOk())
            SetIcon(appIcon);
#endif

        CreateMenus();

        CreateStatusBar();

        panel = new wxPanel(this);

        imageCanvas = new ImageCanvas(panel);

        // Automatically update Fit to Window visibility.
        imageCanvas->SetZoomChangedCallback(
            [this]()
            {
                UpdateFitButton();
            });

        previousButton = new wxButton(
            panel,
            ID_Previous,
            "Previous");

        nextButton = new wxButton(
            panel,
            ID_Next,
            "Next");

        fitButton = new wxButton(
            panel,
            ID_FitToWindow,
            "Fit to Window");

        // Hidden until the user zooms.
        fitButton->Hide();

        imageCounter = new wxStaticText(
            panel,
            wxID_ANY,
            "0 / 0");

        wxBoxSizer *bottomSizer =
            new wxBoxSizer(wxHORIZONTAL);

        bottomSizer->Add(
            previousButton,
            0,
            wxALL | wxALIGN_CENTER_VERTICAL,
            5);

        bottomSizer->Add(
            imageCounter,
            0,
            wxALL | wxALIGN_CENTER_VERTICAL,
            10);

        bottomSizer->Add(
            nextButton,
            0,
            wxALL | wxALIGN_CENTER_VERTICAL,
            5);

        bottomSizer->AddStretchSpacer();

        bottomSizer->Add(
            fitButton,
            0,
            wxALL | wxALIGN_CENTER_VERTICAL,
            5);

        wxBoxSizer *mainSizer =
            new wxBoxSizer(wxVERTICAL);

        mainSizer->Add(
            imageCanvas,
            1,
            wxEXPAND);

        mainSizer->Add(
            bottomSizer,
            0,
            wxEXPAND);

        panel->SetSizer(mainSizer);

        previousButton->Bind(
            wxEVT_BUTTON,
            &MainFrame::ShowPreviousImage,
            this);

        nextButton->Bind(
            wxEVT_BUTTON,
            &MainFrame::ShowNextImage,
            this);

        fitButton->Bind(
            wxEVT_BUTTON,
            [this](wxCommandEvent &)
            {
                imageCanvas->FitToWindow();
            });

        Bind(
            wxEVT_MENU,
            &MainFrame::OnOpen,
            this,
            ID_Open);

        Bind(
            wxEVT_MENU,
            &MainFrame::OnOpenFolder,
            this,
            ID_OpenFolder);

        Bind(
            wxEVT_MENU,
            &MainFrame::OnSaveAs,
            this,
            ID_SaveAs);

        Bind(
            wxEVT_MENU,
            [this](wxCommandEvent &)
            {
                imageCanvas->ZoomIn();
            },
            ID_ZoomIn);

        Bind(
            wxEVT_MENU,
            [this](wxCommandEvent &)
            {
                imageCanvas->ZoomOut();
            },
            ID_ZoomOut);

        Bind(
            wxEVT_MENU,
            [this](wxCommandEvent &)
            {
                imageCanvas->ActualSize();
            },
            ID_ActualSize);

        Bind(
            wxEVT_MENU,
            [this](wxCommandEvent &)
            {
                imageCanvas->FitToWindow();
            },
            ID_FitToWindow);

        Bind(
            wxEVT_MENU,
            [this](wxCommandEvent &)
            {
                Close();
            },
            wxID_EXIT);

        Bind(
            wxEVT_MENU,
            [this](wxCommandEvent &)
            {
                wxMessageBox(
                    "Image Viewer\nBuilt with C++ and wxWidgets.",
                    "About Image Viewer",
                    wxOK | wxICON_INFORMATION,
                    this);
            },
            wxID_ABOUT);

        Bind(
            wxEVT_CHAR_HOOK,
            &MainFrame::OnKeyDown,
            this);

        // Drag and drop on both the panel and image canvas.
        panel->SetDropTarget(new ImageDropTarget(this));
        imageCanvas->SetDropTarget(new ImageDropTarget(this));

        UpdateNavigation();
        UpdateFitButton();
    }

    // --------------------------------------------------------
    // File handling
    // --------------------------------------------------------

    void OnOpen(wxCommandEvent &)
    {
        wxFileDialog dialog(
            this,
            "Open Image",
            "",
            "",
            "Image files (*.jpg;*.jpeg;*.png;*.bmp;*.gif;*.tif;*.tiff)|"
            "*.jpg;*.jpeg;*.png;*.bmp;*.gif;*.tif;*.tiff",
            wxFD_OPEN | wxFD_FILE_MUST_EXIST);

        if (dialog.ShowModal() == wxID_OK)
        {
            LoadImage(dialog.GetPath());
        }
    }

    void OnOpenFolder(wxCommandEvent &)
    {
        wxDirDialog dialog(
            this,
            "Select Image Folder",
            "",
            wxDD_DEFAULT_STYLE | wxDD_DIR_MUST_EXIST);

        if (dialog.ShowModal() == wxID_OK)
        {
            LoadFolder(dialog.GetPath());
        }
    }

    void OnSaveAs(wxCommandEvent &)
    {
        if (!imageCanvas->HasImage() || !currentImage.IsOk())
            return;

        wxFileDialog dialog(
            this,
            "Save Image As",
            "",
            wxFileName(currentPath).GetName() + ".png",
            "PNG image (*.png)|*.png|"
            "JPEG image (*.jpg)|*.jpg|"
            "BMP image (*.bmp)|*.bmp|"
            "TIFF image (*.tif)|*.tif",
            wxFD_SAVE | wxFD_OVERWRITE_PROMPT);

        if (dialog.ShowModal() != wxID_OK)
            return;

        wxString path = dialog.GetPath();

        wxString extension =
            wxFileName(path).GetExt().Lower();

        wxBitmapType type = wxBITMAP_TYPE_PNG;

        if (extension == "jpg" || extension == "jpeg")
            type = wxBITMAP_TYPE_JPEG;
        else if (extension == "bmp")
            type = wxBITMAP_TYPE_BMP;
        else if (extension == "tif" || extension == "tiff")
            type = wxBITMAP_TYPE_TIF;

        if (!currentImage.SaveFile(path, type))
        {
            wxMessageBox(
                "Could not save the image.",
                "Save Error",
                wxOK | wxICON_ERROR,
                this);
        }
    }

    // --------------------------------------------------------
    // Image validation
    // --------------------------------------------------------

    bool IsImageSizeSafe(const wxImage &image)
    {
        if (!image.IsOk())
            return false;

        int width = image.GetWidth();
        int height = image.GetHeight();

        if (width <= 0 || height <= 0)
            return false;

        if (width > MAX_IMAGE_DIMENSION ||
            height > MAX_IMAGE_DIMENSION)
        {
            return false;
        }

        double pixelCount =
            static_cast<double>(width) *
            static_cast<double>(height);

        return pixelCount <= MAX_IMAGE_PIXELS;
    }

    // --------------------------------------------------------
    // Image loading
    // --------------------------------------------------------

    bool IsSupportedImage(const wxString &path)
    {
        wxString extension =
            wxFileName(path).GetExt().Lower();

        return extension == "jpg" ||
               extension == "jpeg" ||
               extension == "png" ||
               extension == "bmp" ||
               extension == "gif" ||
               extension == "tif" ||
               extension == "tiff";
    }

    bool TryLoadImage(
        const wxString &path,
        wxImage &image)
    {
        try
        {
            if (!image.LoadFile(path))
                return false;

            if (!IsImageSizeSafe(image))
                return false;

            return true;
        }
        catch (const std::bad_alloc &)
        {
            wxLogError(
                "Not enough memory to load image: %s",
                path);

            return false;
        }
    }

    void LoadImage(const wxString &path)
    {
        wxImage image;

        if (!TryLoadImage(path, image))
        {
            wxMessageBox(
                "Could not open this image, or it exceeds the allowed size.",
                "Image Error",
                wxOK | wxICON_ERROR,
                this);

            return;
        }

        currentPath = path;
        currentImage = image;

        BuildImageList(
            wxFileName(path).GetPath(),
            path);

        imageCanvas->SetImage(image);

        UpdateStatus();
        UpdateNavigation();
    }

    void LoadFolder(const wxString &folder)
    {
        BuildImageList(folder);

        if (imagePaths.empty())
        {
            wxMessageBox(
                "No supported images found in this folder.",
                "Image Viewer",
                wxOK | wxICON_INFORMATION,
                this);

            return;
        }

        currentIndex = 0;
        ShowImageAt(currentIndex);
    }

    void BuildImageList(
        const wxString &folder,
        const wxString &selectedPath = "")
    {
        imagePaths.clear();

        wxDir directory(folder);

        if (!directory.IsOpened())
            return;

        wxString filename;

        bool found = directory.GetFirst(
            &filename,
            wxEmptyString,
            wxDIR_FILES);

        while (found)
        {
            wxString fullPath =
                folder +
                wxFileName::GetPathSeparator() +
                filename;

            if (IsSupportedImage(fullPath))
                imagePaths.push_back(fullPath);

            found = directory.GetNext(&filename);
        }

        std::sort(
            imagePaths.begin(),
            imagePaths.end(),
            [](const wxString &a, const wxString &b)
            {
                return a.CmpNoCase(b) < 0;
            });

        currentIndex = 0;

        if (!selectedPath.IsEmpty())
        {
            for (size_t i = 0; i < imagePaths.size(); ++i)
            {
                if (imagePaths[i].CmpNoCase(selectedPath) == 0)
                {
                    currentIndex = static_cast<int>(i);
                    break;
                }
            }
        }
    }

    // --------------------------------------------------------
    // Navigation
    // --------------------------------------------------------

    void ShowImageAt(int index)
    {
        if (imagePaths.empty())
            return;

        if (index < 0 ||
            index >= static_cast<int>(imagePaths.size()))
        {
            return;
        }

        wxImage image;

        if (!TryLoadImage(imagePaths[index], image))
        {
            wxMessageBox(
                "This image could not be loaded or exceeds the allowed size.",
                "Image Error",
                wxOK | wxICON_WARNING,
                this);

            return;
        }

        currentIndex = index;
        currentPath = imagePaths[index];
        currentImage = image;

        imageCanvas->SetImage(image);

        UpdateStatus();
        UpdateNavigation();
    }

    void ShowPreviousImage(wxCommandEvent &)
    {
        if (imagePaths.empty())
            return;

        int index = currentIndex - 1;

        if (index < 0)
            index = static_cast<int>(imagePaths.size()) - 1;

        ShowImageAt(index);
    }

    void ShowNextImage(wxCommandEvent &)
    {
        if (imagePaths.empty())
            return;

        int index = currentIndex + 1;

        if (index >= static_cast<int>(imagePaths.size()))
            index = 0;

        ShowImageAt(index);
    }

    void OnKeyDown(wxKeyEvent &event)
    {
        switch (event.GetKeyCode())
        {
        case WXK_LEFT:
            if (imagePaths.size() > 1)
            {
                int index = currentIndex - 1;

                if (index < 0)
                    index = static_cast<int>(imagePaths.size()) - 1;

                ShowImageAt(index);
            }
            return;

        case WXK_RIGHT:
            if (imagePaths.size() > 1)
            {
                int index = currentIndex + 1;

                if (index >= static_cast<int>(imagePaths.size()))
                    index = 0;

                ShowImageAt(index);
            }
            return;

        default:
            event.Skip();
            return;
        }
    }

    // --------------------------------------------------------
    // Drag and drop
    // --------------------------------------------------------

    void HandleDroppedFiles(const wxArrayString &files)
    {
        if (files.empty())
            return;

        wxString path = files[0];

        if (wxDirExists(path))
        {
            LoadFolder(path);
        }
        else if (wxFileExists(path) && IsSupportedImage(path))
        {
            LoadImage(path);
        }
    }

    // --------------------------------------------------------
    // UI updates
    // --------------------------------------------------------

    void UpdateStatus()
    {
        if (!currentImage.IsOk())
            return;

        wxString filename =
            wxFileName(currentPath).GetFullName();

        wxString status = wxString::Format(
            "%s  |  %d x %d",
            filename,
            currentImage.GetWidth(),
            currentImage.GetHeight());

        SetStatusText(status);
    }

    void UpdateNavigation()
    {
        bool enabled = imagePaths.size() > 1;

        previousButton->Enable(enabled);
        nextButton->Enable(enabled);

        if (imagePaths.empty())
        {
            imageCounter->SetLabel("0 / 0");
        }
        else
        {
            imageCounter->SetLabel(
                wxString::Format(
                    "%d / %d",
                    currentIndex + 1,
                    static_cast<int>(imagePaths.size())));
        }

        Layout();
    }

    void UpdateFitButton()
    {
        if (!fitButton || !imageCanvas || !panel)
            return;

        bool shouldShow =
            imageCanvas->HasImage() &&
            imageCanvas->IsZoomed();

        if (fitButton->IsShown() != shouldShow)
        {
            fitButton->Show(shouldShow);

            panel->Layout();
            panel->Refresh();
        }
    }

private:
    ImageCanvas *imageCanvas = nullptr;

    wxPanel *panel = nullptr;

    wxButton *previousButton = nullptr;
    wxButton *nextButton = nullptr;
    wxButton *fitButton = nullptr;

    wxStaticText *imageCounter = nullptr;

    std::vector<wxString> imagePaths;

    int currentIndex = 0;

    wxString currentPath;

    wxImage currentImage;

    // --------------------------------------------------------
    // Menus
    // --------------------------------------------------------

    void CreateMenus()
    {
        wxMenuBar *menuBar = new wxMenuBar();

        wxMenu *fileMenu = new wxMenu();

        fileMenu->Append(
            ID_Open,
            "Open Image...\tCtrl+O");

        fileMenu->Append(
            ID_OpenFolder,
            "Open Folder...\tCtrl+Shift+O");

        fileMenu->AppendSeparator();

        fileMenu->Append(
            ID_SaveAs,
            "Save As...\tCtrl+Shift+S");

        fileMenu->AppendSeparator();

        fileMenu->Append(
            wxID_EXIT,
            "Exit\tAlt+F4");

        wxMenu *viewMenu = new wxMenu();

        viewMenu->Append(
            ID_ZoomIn,
            "Zoom In\tCtrl++");

        viewMenu->Append(
            ID_ZoomOut,
            "Zoom Out\tCtrl+-");

        viewMenu->Append(
            ID_ActualSize,
            "Actual Size\tCtrl+1");

        viewMenu->Append(
            ID_FitToWindow,
            "Fit to Window\tCtrl+0");

        viewMenu->AppendSeparator();

        viewMenu->Append(
            ID_Previous,
            "Previous Image\tLeft");

        viewMenu->Append(
            ID_Next,
            "Next Image\tRight");

        wxMenu *helpMenu = new wxMenu();

        helpMenu->Append(
            wxID_ABOUT,
            "About Image Viewer");

        menuBar->Append(fileMenu, "File");
        menuBar->Append(viewMenu, "View");
        menuBar->Append(helpMenu, "Help");

        SetMenuBar(menuBar);

        // Keyboard shortcuts.
        wxAcceleratorEntry entries[6];

        entries[0].Set(
            wxACCEL_CTRL,
            'O',
            ID_Open);

        entries[1].Set(
            wxACCEL_CTRL | wxACCEL_SHIFT,
            'O',
            ID_OpenFolder);

        entries[2].Set(
            wxACCEL_CTRL | wxACCEL_SHIFT,
            'S',
            ID_SaveAs);

        entries[3].Set(
            wxACCEL_CTRL,
            WXK_ADD,
            ID_ZoomIn);

        entries[4].Set(
            wxACCEL_CTRL,
            WXK_SUBTRACT,
            ID_ZoomOut);

        entries[5].Set(
            wxACCEL_CTRL,
            '0',
            ID_FitToWindow);

        SetAcceleratorTable(
            wxAcceleratorTable(6, entries));
    }
};

// ============================================================
// Drop Target Implementation
// ============================================================

bool ImageDropTarget::OnDropFiles(
    wxCoord,
    wxCoord,
    const wxArrayString &filenames)
{
    if (!mainFrame || filenames.empty())
        return false;

    mainFrame->HandleDroppedFiles(filenames);

    return true;
}

// ============================================================
// Application
// ============================================================

class ImageViewerApp : public wxApp
{
public:
    bool OnInit() override
    {
        wxInitAllImageHandlers();

        MainFrame *frame = new MainFrame();

        frame->Show();

        // Open image passed from Explorer / Open With.
        if (argc > 1)
        {
            wxString path = argv[1];

            if (wxFileExists(path) || wxDirExists(path))
            {
                frame->HandleDroppedFiles(
                    wxArrayString{path});
            }
        }

        return true;
    }
};

wxIMPLEMENT_APP(ImageViewerApp);
