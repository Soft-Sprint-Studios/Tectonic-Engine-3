/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <QObject>
#include <QPointer>
#include <QString>
#include <QTimer>
#include <memory>

namespace Editor
{
    class SoundPreview : public QObject
    {
        Q_OBJECT

    public:
        static SoundPreview& Instance();

        bool Play(const QString& gameDir, const QString& soundPath, QObject* owner);
        void Stop();
        void Shutdown();

        bool IsPlaying() const
        {
            return m_playing;
        }
        bool IsPlayingFor(const QObject* owner) const
        {
            return m_playing && m_owner == owner;
        }

    signals:
        void StateChanged(bool playing, QObject* owner);

    private:
        explicit SoundPreview(QObject* parent = nullptr);
        ~SoundPreview() override;

        bool EnsureDevice();
        QString ResolvePath(const QString& gameDir, const QString& rawPath) const;
        void PollState();

        struct Impl;
        std::unique_ptr<Impl> m_impl;

        QTimer m_pollTimer;
        QPointer<QObject> m_owner;
        bool m_playing = false;
        bool m_deviceFailed = false;
        bool m_shutdownHooked = false;
    };
} // namespace Editor
