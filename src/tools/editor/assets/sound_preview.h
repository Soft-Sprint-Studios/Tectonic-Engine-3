/*
 * MIT License
 *
 * Copyright (c) 2025-2027 Soft Sprint Studios
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */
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
